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
#include <string.h>
#include <signal.h>
#include <rtscamkit.h>
#include <rtsavapi.h>
#include <rtsaudio.h>
#include <getopt.h>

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
	fprintf(stdout, "\tcapture audio and encode to ulaw\n");
	fprintf(stdout, "\tuse ctrt + c to quit capture\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_audio_capture_encode [FILE]...\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_audio_capture_encode target.ulaw\n");
}

int main(int argc, char *argv[])
{
	int ret;
	int frame_num = 0;
	int capture = -1;
	int encode = -1;
	int c;
	struct rts_audio_attr attr;
	FILE *fp = NULL;

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	rts_set_log_mask(RTS_LOG_MASK_CONS);

	if (argc < 2) {
		RTS_INFO("please assign ulaw file\n");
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
	ret = rts_av_init();
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("rts_av_init fail\n");
		return ret;
	}

	memset(&attr, 0, sizeof(attr));
	snprintf(attr.dev_node, sizeof(attr.dev_node), "hw:0,1");
	attr.rate = 8000;
	attr.format = 16;
	attr.channels = 1;

	capture = rts_av_create_audio_capture_chn(&attr);
	if (RTS_IS_ERR(capture)) {
		ret = capture;
		goto exit;
	}
	RTS_INFO("audio capture chn : %d\n", capture);

	encode = rts_av_create_audio_encode_chn(RTS_AUDIO_TYPE_ID_ULAW, 0);
	if (RTS_IS_ERR(encode)) {
		ret = encode;
		goto exit;
	}
	RTS_INFO("encode capture chn : %d\n", encode);

	ret = rts_av_bind(capture, encode);
	if (ret) {
		RTS_ERR("fail to bind capture and encode, ret = %d\n", ret);
		goto exit;
	}

	ret = rts_av_enable_chn(capture);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("enable audio capture fail, ret = %d\n", ret);
		goto  exit;
	}

	ret = rts_av_enable_chn(encode);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("enable audio encode fail, ret = %d\n", ret);
		goto  exit;
	}

	rts_av_start_recv(encode);

	if (argc > 1)
		fp = fopen(argv[1], "wb");

	while (!g_exit) {
		struct rts_av_buffer *buffer = NULL;

		usleep(1000);

		ret = rts_av_poll(encode);
		if (RTS_IS_ERR(ret))
			continue;
		if (RTS_IS_ERR(rts_av_recv(encode, &buffer)))
			continue;

		if (!buffer)
			continue;

		frame_num++;
		if (fp)
			fwrite(buffer->vm_addr, 1, buffer->bytesused, fp);
		RTS_SAFE_RELEASE(buffer, rts_av_put_buffer);
	}

	rts_av_stop_recv(encode);

	rts_av_disable_chn(encode);
	rts_av_disable_chn(capture);
	rts_av_unbind(encode, capture);

	RTS_INFO("get %d frames\n", frame_num);
exit:
	RTS_SAFE_CLOSE(encode, rts_av_destroy_chn);
	RTS_SAFE_CLOSE(capture, rts_av_destroy_chn);
	rts_av_release();

	RTS_SAFE_RELEASE(fp, fclose);

	return ret;
}
