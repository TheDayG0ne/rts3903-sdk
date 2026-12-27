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
#include <rtsavapi.h>
#include <rtsaudio.h>
#include <getopt.h>


#define RTS_AUDIO_HEADER_LENGTH_MAX	0x44

struct option longopts[] = {
	{"help", no_argument, NULL, 'h'},
	{0, 0, 0, 0}
};

static int g_exit;
static void Termination(int sign)
{
	g_exit = 1;
}

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\tplay wav file\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_audio_playback [FILE]...\n");
	fprintf(stdout, "\t[FILE] must be an audio file in wav format.\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_audio_playback source.wav\n");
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
	int *buffer_count = master;

	RTS_SAFE_RELEASE(buffer, rts_av_delete_buffer);

	if (buffer_count)
		atomic_dec(buffer_count);
}

int main(int argc, char *argv[])
{
	int ret;
	int playback = -1;
	uint32_t chunk_bytes;
	struct rts_audio_attr attr;
	int head_length = 0;
	FILE *fp = NULL;
	int buffer_count = 0;
	const int BUFFER_THD = 2;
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

	fp = fopen(argv[1], "rb");
	if (!fp) {
		RTS_ERR("fail to open %s: %s\n",
			argv[1], strerror(errno));
		return RTS_RETURN(RTS_E_OPEN_FAIL);
	}

	memset(&attr, 0, sizeof(attr));

	ret = analyze_audio_header(fp, &attr, &head_length);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("analyze audio header fail, ret = %d\n", ret);
		goto exit;
	}
	snprintf(attr.dev_node, sizeof(attr.dev_node), "hw:0,1");
	fseek(fp, head_length, SEEK_SET);

	RTS_INFO("rate = %d, format bit = %d, channels = %d\n",
		 attr.rate, attr.format, attr.channels);
	chunk_bytes = attr.rate / 32 * attr.channels * attr.format / 8;

	ret = rts_av_init();
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("rts_av_init fail\n");
		goto exit;
	}

	playback = rts_av_create_audio_playback_chn(&attr);
	if (RTS_IS_ERR(playback)) {
		RTS_ERR("create audio playback chn fail, ret = %d\n", playback);
		goto exit1;
	}

	ret = rts_av_enable_chn(playback);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("enable audio playback fail, ret = %d\n", ret);
		goto exit1;
	}

	rts_av_start_send(playback);

	while (!g_exit) {
		struct rts_av_buffer *buffer = NULL;

		usleep(1000);

		if (feof(fp) && rts_av_is_idle(playback))
			finish++;
		else
			finish = 0;

		if (finish >= 30) {
			RTS_INFO("finish\n");
			g_exit = 1;
		}

		if (buffer_count >= BUFFER_THD)
			continue;

		buffer = rts_av_new_buffer(chunk_bytes);
		if (!buffer) {
			RTS_ERR("alloc buffer fail\n");
			continue;
		}

		rts_av_set_buffer_callback(buffer,
					   &buffer_count, recycle_buffer);
		atomic_inc(&buffer_count);
		rts_av_get_buffer(buffer);

		ret = fread(buffer->vm_addr, 1, chunk_bytes, fp);
		if (ret > 0) {
			buffer->bytesused = ret;
			buffer->timestamp = 0;
			rts_av_send(playback, buffer);
		}

		RTS_SAFE_RELEASE(buffer, rts_av_put_buffer);
	}

	rts_av_stop_send(playback);
	rts_av_disable_chn(playback);
exit1:
	RTS_SAFE_CLOSE(playback, rts_av_destroy_chn);
	rts_av_release();
exit:
	RTS_SAFE_RELEASE(fp, fclose);

	return ret;
}
