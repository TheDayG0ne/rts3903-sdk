/*
 * Realtek Semiconductor Corp.
 *
 * example_audio_capture.c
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


#define RTS_AUDIO_HEADER_LENGTH_MAX	0x44
#define RTS_AUDIO_ENC_MAX_BUF_NUM	3


struct option longopts[] = {
	{"help", no_argument, NULL, 'h'},
	{0, 0, 0, 0}
};

struct __encode_info {
	int encode;
	int resample;
	uint32_t chunk_bytes;
	FILE *fp;
	FILE *fout;
	struct rts_audio_attr attr;
	struct rts_av_buffer *buffers[RTS_AUDIO_ENC_MAX_BUF_NUM];
	Queue idles;
};

static int g_exit;
static void Termination(int sign)
{
	g_exit = 1;
}

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\tencode wav file to ulaw file\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_audio_encode [FILE]...[FILE]...\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_audio_encode souce.wav target.ulaw\n");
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

void recycle_buffer(void *master, struct rts_av_buffer *buffer)
{
	struct __encode_info *info = master;
	int ret;

	if (g_exit)
		return;

	if (info && info->fp) {
		if (feof(info->fp))
			return;

		ret = fread(buffer->vm_addr, 1, info->chunk_bytes, info->fp);
		if (ret == 0)
			return;

		buffer->bytesused = ret;
		buffer->timestamp = 0;
		rts_queue_push_back(info->idles, rts_av_get_buffer(buffer));
	}
}

int print_encode_ability(struct __encode_info *info)
{
	struct rts_audio_ability_t *abiltiy = NULL;
	int i;
	int ret;

	RTS_ASSERT(info);

	if (info->encode < 0)
		return RTS_RETURN(RTS_E_NOT_OPEN);

	ret = rts_av_query_audio_encode_ability(info->encode, &abiltiy);
	if (RTS_IS_ERR(ret) || !abiltiy)
		return ret;

	for (i = 0; i < abiltiy->number; i++) {
		struct rts_audio_param *param = abiltiy->ability + i;

		RTS_INFO("rate = %d, format = %d, channels =  %d\n",
			 param->rate, param->format, param->channels);
	}

	RTS_SAFE_RELEASE(abiltiy, rts_av_release_audio_encode_ability);

	return RTS_OK;
}

int start_encode(struct __encode_info *info)
{
	struct rts_av_profile profile;
	int i;
	int ret;
	int codec_samplerate = 8000;
	int codec_format = 16;
	int codec_channels = 1;

	RTS_ASSERT(info);

	info->encode = rts_av_create_audio_encode_chn(RTS_AUDIO_TYPE_ID_ULAW,
						      0);
	if (RTS_IS_ERR(info->encode)) {
		RTS_ERR("create audio encode chn fail, ret = %d\n",
			info->encode);
		ret = info->encode;
		goto exit;
	}
	rts_av_get_profile(info->encode, &profile);
	codec_samplerate = profile.audio.samplerate;
	codec_format = profile.audio.bitfmt;
	codec_channels = profile.audio.channels;

	info->resample = rts_av_create_audio_resample_chn(
				codec_samplerate, codec_format,
						codec_channels);

	profile.fmt = RTS_A_FMT_AUDIO;
	profile.audio.samplerate = info->attr.rate;
	profile.audio.bitfmt = info->attr.format;
	profile.audio.channels = info->attr.channels;
	ret = rts_av_set_profile(info->resample, &profile);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("set resample fail, ret = %d\n", ret);
		goto exit;
	}

	ret = rts_av_bind(info->resample, info->encode);
	if (ret) {
		RTS_ERR("fail to bind resample and encode, ret = %d\n", ret);
		goto exit;
	}

	ret = rts_av_enable_chn(info->encode);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("enable audio encode fail, ret = %d\n", ret);
		goto exit;
	}

	ret = rts_av_enable_chn(info->resample);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("enable audio resample fail, ret = %d\n", ret);
		goto exit;
	}

	rts_av_start_send(info->resample);
	rts_av_start_recv(info->encode);

	for (i = 0; i < RTS_ARRAY_SIZE(info->buffers); i++) {
		struct rts_av_buffer *buffer =
				rts_av_get_buffer(info->buffers[i]);

		rts_av_set_buffer_callback(buffer, info, recycle_buffer);
		RTS_SAFE_RELEASE(buffer, rts_av_put_buffer);
	}

	return RTS_OK;
exit:
	RTS_SAFE_CLOSE(info->encode, rts_av_destroy_chn);
	RTS_SAFE_CLOSE(info->resample, rts_av_destroy_chn);
	return ret;
}

void stop_encode(struct __encode_info *info)
{
	int i;

	RTS_ASSERT(info);

	rts_av_stop_recv(info->encode);
	rts_av_stop_send(info->resample);
	rts_av_disable_chn(info->encode);
	rts_av_disable_chn(info->resample);

	RTS_SAFE_CLOSE(info->encode, rts_av_destroy_chn);
	RTS_SAFE_CLOSE(info->resample, rts_av_destroy_chn);

	for (i = 0; i < RTS_ARRAY_SIZE(info->buffers); i++)
		rts_av_set_buffer_callback(info->buffers[i], NULL, NULL);
}

int test_encode(struct __encode_info *info)
{
	struct rts_av_buffer *buffer = NULL;
	struct rts_av_profile profile;
	int ret;

	RTS_ASSERT(info);

	if (!rts_queue_empty(info->idles)) {
		buffer = rts_queue_pop(info->idles);

		profile.fmt = RTS_A_FMT_AUDIO;
		profile.audio.samplerate = info->attr.rate;
		profile.audio.bitfmt = info->attr.format;
		profile.audio.channels = info->attr.channels;
		ret = rts_av_set_buffer_profile(buffer, &profile);
		if (RTS_IS_ERR(ret)) {
			RTS_ERR("set buffer profile fail, ret = %d\n", ret);
			return ret;
		}

		rts_av_send(info->resample, buffer);
		RTS_SAFE_RELEASE(buffer, rts_av_put_buffer);
	}

	ret = rts_av_poll(info->encode);
	if (RTS_IS_ERR(ret))
		return ret;

	ret = rts_av_recv(info->encode, &buffer);
	if (RTS_IS_ERR(ret))
		return ret;

	if (!buffer)
		return RTS_RETURN(RTS_E_GET_FAIL);

	if (info->fout)
		fwrite(buffer->vm_addr, 1, buffer->bytesused, info->fout);

	RTS_SAFE_RELEASE(buffer, rts_av_put_buffer);

	return RTS_OK;
}

int clear_info(struct __encode_info *info)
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

int init_info(struct __encode_info *info)
{
	int head_length = 0;
	int i;
	int ret;

	RTS_ASSERT(info);
	RTS_ASSERT(info->fp);

	ret = analyze_audio_header(info->fp, &info->attr, &head_length);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("analyze audio header fail, ret = %d\n", ret);
		return ret;
	}

	snprintf(info->attr.dev_node, sizeof(info->attr.dev_node), "hw:0,1");
	fseek(info->fp, head_length, SEEK_SET);

	info->chunk_bytes = info->attr.rate / 32 * info->attr.channels *
			    info->attr.format / 8;
	RTS_INFO("rate = %d, format bit = %d, channels = %d\n",
		 info->attr.rate, info->attr.format, info->attr.channels);
	RTS_INFO("chunk_bytes = %d\n", info->chunk_bytes);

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
	clear_info(info);
	return ret;
}

int main(int argc, char *argv[])
{
	int ret;
	struct __encode_info info;
	int finish = 0;
	int c;

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	rts_set_log_mask(RTS_LOG_MASK_CONS);

	if (argc < 2) {
		RTS_INFO("please assign audio file\n");
		RTS_INFO("use -h to get help info\n");
		return RTS_OK;
	}

	while ((c = getopt_long(argc, argv,
				":h", longopts, NULL)) != -1) {
		switch (c) {
		case 'h':
			print_help_info();
			return RTS_OK;
		}
	}

	memset(&info, 0, sizeof(info));
	info.encode = -1;
	info.resample = -1;

	ret = rts_av_init();
	if (RTS_IS_ERR(ret))
		return ret;

	info.fp = fopen(argv[1], "rb");
	if (!info.fp) {
		RTS_ERR("fail to open %s: %s\n",
			argv[1], strerror(errno));
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}
	if (argc > 2)
		info.fout = fopen(argv[2], "wb");
	else
		info.fout = fopen("a.aac", "wb");

	ret = init_info(&info);
	if (RTS_IS_ERR(ret))
		goto exit;

	ret = start_encode(&info);
	if (RTS_IS_ERR(ret))
		goto exit;

	print_encode_ability(&info);

	while (!g_exit) {
		ret = test_encode(&info);

		if (feof(info.fp) && rts_av_is_idle(info.encode))
			finish++;
		else
			finish = 0;

		if (finish >= 30) {
			RTS_INFO("finish\n");
			g_exit = 1;
		}

		usleep(1000);
	}

	stop_encode(&info);
exit:
	clear_info(&info);
	RTS_SAFE_RELEASE(info.fp, fclose);
	RTS_SAFE_RELEASE(info.fout, fclose);

	rts_av_release();

	return ret;
}
