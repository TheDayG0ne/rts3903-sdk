/*
 * Realtek Semiconductor Corp.
 *
 * example_audio_resample.c
 *
 * Copyright (C) 2017      Ming Qian<ming_qian@realsil.com.cn>
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <signal.h>
#include <rtscamkit.h>
#include <rts_queue.h>
#include <rtsavapi.h>
#include <rtsaudio.h>
#include <getopt.h>
#include <sys/time.h>

#define RTS_AUDIO_HEADER_LENGTH_MAX	0x44

struct option longopts[] = {
		{"help", no_argument, NULL, 'h'},
		{"rate", required_argument, NULL, 'r'},
		{"format", required_argument, NULL, 'f'},
		{"channels", required_argument, NULL, 'c'},
		{"input", required_argument, NULL, 'i'},
		{"output", required_argument, NULL, 'o'},
		{0, 0, 0, 0}
};

struct __resample_info {
	int resample;
	uint32_t chunk_bytes;
	FILE *fin;
	FILE *fout;
	struct rts_audio_attr attr_out;
	struct rts_audio_attr attr_in;
	struct rts_av_buffer *buffers[2];
	Queue idles;
	int end;
};

static int g_exit;
static void Termination(int sign)
{
	g_exit = 1;
}

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\tresample .wav audio file\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_audio_resample");
	fprintf(stdout, " [-i FILE] [-o FILE] [-r rate]");
	fprintf(stdout, " [-c channel] [-f format]\n");
	fprintf(stdout, "\ti--input file name\n");
	fprintf(stdout, "\to--output file name\n");
	fprintf(stdout, "\tr--output rate\n");
	fprintf(stdout, "\tc--output channel\n");
	fprintf(stdout, "\tf--output format\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_audio_resample -i in.wav -o out.wav");
	fprintf(stdout, " -r 44100 -c 2 -f 16\n");
}

void recycle_buffer(void *master, struct rts_av_buffer *buffer)
{
	struct __resample_info *info = master;

	if (g_exit)
		return;

	buffer->bytesused = 0;
	buffer->timestamp = 0;
	rts_queue_push_back(info->idles, rts_av_get_buffer(buffer));
}

int start_resample(struct __resample_info *info)
{
	struct rts_av_profile profile;
	int i;
	int ret;

	RTS_ASSERT(info);

	info->resample = rts_av_create_audio_resample_chn(info->attr_out.rate,
				info->attr_out.format, info->attr_out.channels);
	if (RTS_IS_ERR(info->resample)) {
		RTS_ERR("create audio resample chn fail, ret = %d\n",
			info->resample);
		ret = info->resample;
		goto error;
	}

	profile.fmt = RTS_A_FMT_AUDIO;
	profile.audio.samplerate = info->attr_in.rate;
	profile.audio.bitfmt = info->attr_in.format;
	profile.audio.channels = info->attr_in.channels;
	ret = rts_av_set_profile(info->resample, &profile);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("set resample fail, ret = %d\n", ret);
		goto error;
	}

	rts_av_enable_chn(info->resample);

	rts_av_start_send(info->resample);
	rts_av_start_recv(info->resample);

	for (i = 0; i < RTS_ARRAY_SIZE(info->buffers); i++) {
		struct rts_av_buffer *buffer =
				rts_av_get_buffer(info->buffers[i]);

		rts_av_set_buffer_callback(buffer, info, recycle_buffer);
		RTS_SAFE_RELEASE(buffer, rts_av_put_buffer);
	}

	return RTS_OK;
error:
	RTS_SAFE_CLOSE(info->resample, rts_av_destroy_chn);
	return ret;
}

void stop_resample(struct __resample_info *info)
{
	int i;

	rts_av_stop_recv(info->resample);
	rts_av_stop_send(info->resample);

	rts_av_disable_chn(info->resample);

	RTS_SAFE_CLOSE(info->resample, rts_av_destroy_chn);

	for (i = 0; i < RTS_ARRAY_SIZE(info->buffers); i++)
		rts_av_set_buffer_callback(info->buffers[i], NULL, NULL);
}

int analyze_audio_header(FILE *fp, struct rts_audio_attr *attr,
			 int *head_length)
{
	int ret;
	int cksize;
	char buffer[RTS_AUDIO_HEADER_LENGTH_MAX];

	RTS_ASSERT(attr);
	RTS_ASSERT(fp);
	RTS_ASSERT(head_length);

	ret = fread(buffer, 1, RTS_AUDIO_HEADER_LENGTH_MAX, fp);
	if (ret != RTS_AUDIO_HEADER_LENGTH_MAX) {
		RTS_ERR("fail to read file header : %d\n", ret);
		ret = RTS_RETURN(RTS_E_READ_FAIL);
		goto exit;
	}

	attr->channels = (unsigned int)(buffer[0x16] & 0xff) |
			 ((unsigned int)(buffer[0x17] & 0xff) << 8);
	attr->rate = (unsigned int)(buffer[0x18] & 0xff) |
		     ((unsigned int)(buffer[0x19] & 0xff) << 8) |
		     ((unsigned int)(buffer[0x1a] & 0xff) << 16) |
		     ((unsigned int)(buffer[0x1b] & 0xff) << 24);
	attr->format = (unsigned int)(buffer[0x22] & 0xff) |
		       ((unsigned int)(buffer[0x23] & 0xff) << 8);
	cksize = (unsigned int)(buffer[0x10] & 0xff) |
		 ((unsigned int)(buffer[0x11] & 0xff) << 8) |
		 ((unsigned int)(buffer[0x12] & 0xff) << 16) |
		 ((unsigned int)(buffer[0x13] & 0xff) << 24);
	switch (cksize) {
	case 16:
		*head_length = 0x2C;
		break;
	case 18:
		*head_length = 0x2E;
		break;
	case 40:
		*head_length = 0x44;
		break;
	default:
		RTS_ERR("unknown chunk size: %d\n", cksize);
		ret = RTS_RETURN(RTS_E_UNKNOWN);
		goto exit;
	}
	ret = RTS_OK;
exit:
	return ret;
}

int test_resample(struct __resample_info *info)
{
	struct rts_av_buffer *buffer = NULL;
	struct rts_av_profile profile;
	int ret;

	RTS_ASSERT(info);

	if (!rts_queue_empty(info->idles)) {
		buffer = rts_queue_pop(info->idles);

		if (!feof(info->fin)) {
			ret = fread(buffer->vm_addr, 1,
						info->chunk_bytes, info->fin);
			if (ret == 0)
				return RTS_OK;

			buffer->bytesused = ret;
			buffer->timestamp = 0;
		} else if (info->end == 0) {
			info->end = 1;
			buffer->bytesused = 0;
			buffer->timestamp = 0;
		} else {
			return RTS_OK;
		}

		profile.fmt = RTS_A_FMT_AUDIO;
		profile.audio.samplerate = info->attr_in.rate;
		profile.audio.bitfmt = info->attr_in.format;
		profile.audio.channels = info->attr_in.channels;
		ret = rts_av_set_buffer_profile(buffer, &profile);
		if (RTS_IS_ERR(ret)) {
			RTS_ERR("set buffer profile fail, ret = %d\n", ret);
			return ret;
		}

		rts_av_send(info->resample, buffer);
		RTS_SAFE_RELEASE(buffer, rts_av_put_buffer);
	}

	ret = rts_av_poll(info->resample);
	if (RTS_IS_ERR(ret))
		return ret;

	ret = rts_av_recv(info->resample, &buffer);
	if (RTS_IS_ERR(ret))
		return ret;

	if (!buffer)
		return RTS_RETURN(RTS_E_GET_FAIL);

	if (info->fout)
		fwrite(buffer->vm_addr, 1, buffer->bytesused, info->fout);

	RTS_SAFE_RELEASE(buffer, rts_av_put_buffer);

	return RTS_OK;
}

int clear_resample_info(struct __resample_info *info)
{
	int i;

	RTS_ASSERT(info);

	for (i = 0; i < RTS_ARRAY_SIZE(info->buffers); i++)
		rts_av_set_buffer_callback(info->buffers[i], NULL, NULL);

	if (info->idles) {
		rts_queue_clear(info->idles,
				(cleanup_item_func)rts_av_put_buffer);
		RTS_SAFE_RELEASE(info->idles, rts_queue_destroy);
	}

	for (i = 0; i < RTS_ARRAY_SIZE(info->buffers); i++)
		RTS_SAFE_RELEASE(info->buffers[i], rts_av_delete_buffer);

	return RTS_OK;
}

int init_resample_info(struct __resample_info *info)
{
	int head_length = 0;
	int i;
	int ret;

	RTS_ASSERT(info);

	ret = analyze_audio_header(info->fin, &info->attr_in, &head_length);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("analyze audio header fail, ret = %d\n", ret);
		return ret;
	}

	fseek(info->fin, head_length, SEEK_SET);

	RTS_INFO("rate = %d, format bit = %d, channels = %d\n",
						info->attr_in.rate,
						info->attr_in.format,
						info->attr_in.channels);

	info->chunk_bytes = info->attr_in.rate / 30 *
			info->attr_in.channels * info->attr_in.format / 8;

	info->idles = rts_queue_init();
	if (!info->idles)
		return RTS_RETURN(RTS_E_NO_MEMORY);

	for (i = 0; i < RTS_ARRAY_SIZE(info->buffers); i++) {
		info->buffers[i] = rts_av_new_buffer(info->chunk_bytes);
		if (!info->buffers[i]) {
			ret = RTS_RETURN(RTS_E_NO_MEMORY);
			goto exit;
		}
	}
	return RTS_OK;
exit:
	clear_resample_info(info);
	return ret;
}

int main(int argc, char *argv[])
{
	struct __resample_info info;
	int finish = 0;
	int ret;
	int c;
	int out_rate = 11025;
	int out_fmt = 16;
	int out_chn = 2;
	char *f_in = NULL;
	char *f_out = NULL;

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	rts_set_log_mask(RTS_LOG_MASK_CONS);

	if (argc < 2) {
		RTS_INFO("use -h to get help info\n");
		return RTS_OK;
	}

	while ((c = getopt_long(argc, argv,
				"hr:f:c:i:o:", longopts, NULL)) != -1) {
		switch (c) {
		case 'h':
			print_help_info();
			return RTS_OK;
		case 'r':
			out_rate = (int)strtol(optarg, NULL, 0);
			break;
		case 'f':
			out_fmt = (int)strtol(optarg, NULL, 0);
			break;
		case 'c':
			out_chn = (int)strtol(optarg, NULL, 0);
			break;
		case 'i':
			f_in = optarg;
			break;
		case 'o':
			f_out = optarg;
			break;
		}
	}
	memset(&info, 0, sizeof(info));
	info.resample = -1;
	info.end = 0;

	ret = rts_av_init();
	if (RTS_IS_ERR(ret))
		return ret;

	if (f_in == NULL || f_out == NULL) {
		RTS_ERR("filename is NULL\n");
		RTS_INFO("use -h to get help info\n");
		goto exit;
	}

	info.fin = fopen(f_in, "rb");
	if (!info.fin) {
		RTS_ERR("fail to open %s: %s\n",
			f_in, strerror(errno));
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}

	info.fout = fopen(f_out, "wb");

	if (!info.fout) {
		RTS_ERR("fail to open %s: %s\n",
			f_out, strerror(errno));
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit1;
	}

	ret = init_resample_info(&info);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("init info fail, ret = %d\n", ret);
		goto exit2;
	}

	info.attr_out.channels = out_chn;
	info.attr_out.rate = out_rate;
	info.attr_out.format = out_fmt;
	ret = start_resample(&info);

	if (RTS_IS_ERR(ret)) {
		RTS_ERR("start resample fail, ret = %d\n", ret);
		goto exit3;
	}

	while (!g_exit) {
		test_resample(&info);

		if (feof(info.fin) && rts_av_is_idle(info.resample))
			finish++;
		else
			finish = 0;

		if (finish >= 30) {
			usleep(1000 * 1000 * 1);
			RTS_INFO("finish\n");
			g_exit = 1;
		}

		usleep(1000);
	}

	stop_resample(&info);
exit3:
	clear_resample_info(&info);
exit2:
	RTS_SAFE_RELEASE(info.fout, fclose);
exit1:
	RTS_SAFE_RELEASE(info.fin, fclose);
exit:
	rts_av_release();

	return ret;
}
