/*
 * Realtek Semiconductor Corp.
 *
 * example/example_h264_crop.c
 *
 * Copyright (C) 2018      Fei Li<fei_li@apowertec.com>
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <getopt.h>
#include <signal.h>
#include <rtscamkit.h>
#include <rtsavapi.h>
#include <rtstream.h>
#include <rtsvideo.h>

#define	WIDTH		1280
#define	HEIGHT		720

struct __dbg_strm {
	int isp;
	int h264;
};

static int g_exit;
static void Termination(int sign)
{
	g_exit = 1;
}

struct option longopts[] = {
	{"left", required_argument, NULL, 'l'},
	{"top", required_argument, NULL, 't'},
	{"right", required_argument, NULL, 'r'},
	{"bottom", required_argument, NULL, 'b'},
	{"help", no_argument, NULL, 'h'},
	{0, 0, 0, 0}
};

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\texample for h264 crop\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_h264_crop");
	fprintf(stdout, " [-l left] [-t top] [-r rigth] [-b bottom]\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_h264_crop -l 0 -t 0 -r 640 -b 480\n");
}

struct __dbg_strm create_stream(void)
{
	int ret = -1;
	struct rts_h264_attr h264_attr;
	struct rts_isp_attr isp_attr;
	struct rts_av_profile av_profile_isp;
	struct __dbg_strm strm;

	isp_attr.isp_id = 0;
	isp_attr.isp_buf_num = 2;
	strm.isp = rts_av_create_isp_chn(&isp_attr);
	if (strm.isp < 0) {
		RTS_ERR("fail to create isp chn, ret = %d\n", strm.isp);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
	}

	av_profile_isp.fmt = RTS_V_FMT_YUV420SEMIPLANAR;
	av_profile_isp.video.width = WIDTH;
	av_profile_isp.video.height = HEIGHT;
	av_profile_isp.video.numerator = 1;
	av_profile_isp.video.denominator = 15;

	ret = rts_av_set_profile(strm.isp, &av_profile_isp);
	if (ret)
		RTS_ERR("set isp profile fail, ret = %d\n", ret);

	h264_attr.gop = 30;
	h264_attr.qp = 35;
	h264_attr.bps = 2000000;
	h264_attr.rotation = 0;
	h264_attr.videostab = 0;
	h264_attr.level = H264_LEVEL_4;

	strm.h264 = rts_av_create_h264_chn(&h264_attr);
	if (strm.h264 < 0) {
		RTS_ERR("fail to create h264 chn, ret = %d\n", strm.h264);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
	}

	ret = rts_av_bind(strm.isp, strm.h264);
	if (ret)
		RTS_ERR("fail to bind isp and h264, ret %d\n", ret);

	return strm;
}

int test_h264_crop(struct __dbg_strm strm, struct rts_video_rect *set_rect)
{
	int ret = -1;
	FILE *pfile = NULL;
	unsigned int crop_w = 0;
	unsigned int crop_h = 0;
	unsigned int key_frame_num = 0;
	struct rts_video_rect get_rect;
	struct rts_av_buffer *buffer = NULL;

	if (set_rect->right > WIDTH || set_rect->bottom > HEIGHT)
		return RTS_OK;

	crop_w = set_rect->right - set_rect->left;
	crop_h = set_rect->bottom - set_rect->top;

	if (crop_w % 16 || crop_h % 2) {
		printf("crop_w must be multiples of 16, ");
		printf("and crop_h must be multiples of 2!\n");
		return -1;
	}

	ret = rts_av_set_h264_crop(strm.h264, set_rect);
	if (RTS_IS_ERR(ret)) {
		printf("rts_av_set_h264_crop failed,");
		printf("ret = %d\n", ret);
		goto exit;
	}

	rts_av_enable_chn(strm.isp);
	rts_av_enable_chn(strm.h264);
	if (RTS_IS_ERR(ret)) {
		printf("rts_av_enable_chn failed, ret = %d\n", ret);
		goto exit;
	}

	ret = rts_av_start_recv(strm.h264);
	if (RTS_IS_ERR(ret)) {
		printf("rts_start_chn failed, ret = %d\n", ret);
		goto exit;
	}

	pfile = fopen("crop_out.h264", "wb");
	while (!g_exit) {
		usleep(1000);
		if (rts_av_poll(strm.h264))
			continue;
		if (rts_av_recv(strm.h264, &buffer))
			continue;
		if (buffer) {
			if (buffer->flags & RTSTREAM_PKT_FLAG_KEY)
				key_frame_num++;
			if (key_frame_num == 1) {
				ret = rts_av_get_h264_crop(strm.h264,
								&get_rect);
				if (RTS_IS_ERR(ret)) {
					printf("rts_av_get_h264_crop failed,");
					printf("ret = %d\n", ret);
					goto exit;
				}
				printf("get_rect:\n");
				printf("\tleft = %d\n", get_rect.left);
				printf("\ttop = %d\n", get_rect.top);
				printf("\tright = %d\n", get_rect.right);
				printf("\tbottom = %d\n", get_rect.bottom);
				ret = (get_rect.left == set_rect->left) ? 0 : 1;
				ret |= (get_rect.top == set_rect->top) ? 0 : 1;
				ret |= (get_rect.right == set_rect->right)
								? 0 : 1;
				ret |= (get_rect.bottom == set_rect->bottom)
								? 0 : 1;
				if (RTS_IS_ERR(ret)) {
					printf("check rts_av_get_h264_crop ");
					printf("failed, param error,");
					printf("ret = %d\n", ret);
					goto exit;
				}
			}
			if (pfile)
				fwrite(buffer->vm_addr, 1,
					buffer->bytesused, pfile);
			rts_av_put_buffer(buffer);
			buffer = NULL;
		}
	}
	RTS_SAFE_RELEASE(pfile, fclose);

exit:
	if (strm.h264 >= 0) {
		rts_av_disable_chn(strm.h264);
		rts_av_destroy_chn(strm.h264);
		strm.h264 = -1;
	}
	if (strm.isp >= 0) {
		rts_av_disable_chn(strm.isp);
		rts_av_destroy_chn(strm.isp);
		strm.isp = -1;
	}
	return ret;
}

int main(int argc, char *argv[])
{
	int ret;
	int c;
	struct __dbg_strm strm;
	struct rts_video_rect set_rect;

	rts_set_log_mask(RTS_LOG_MASK_CONS);

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	ret = rts_av_init();
	if (ret)
		return ret;

	set_rect.left = 0;
	set_rect.top = 0;
	set_rect.right = 320;
	set_rect.bottom = 240;

	if (argc < 2) {
		printf("need more parameters\n");
		printf("use -h to get help info\n");
		return -1;
	}

	while ((c = getopt_long(argc, argv,
				":hl:t:r:b:", longopts, NULL)) != -1) {
		switch (c) {
		case 'h':
			print_help_info();
			return RTS_OK;
		case 'l':
			set_rect.left = (uint32_t)strtol(optarg, NULL, 0);
			break;
		case 't':
			set_rect.top = (uint32_t)strtol(optarg, NULL, 0);
			break;
		case 'r':
			set_rect.right = (uint32_t)strtol(optarg, NULL, 0);
			break;
		case 'b':
			set_rect.bottom = (uint32_t)strtol(optarg, NULL, 0);
			break;
		case '?':
			RTS_ERR("invalid param: -%c\n", optopt);
			return -1;
		}
	}

	strm = create_stream();
	printf("set_rect:\n");
	printf("\tleft = %d\n\ttop = %d\n\tright = %d\n\tbottom = %d\n",
		set_rect.left, set_rect.top, set_rect.right, set_rect.bottom);
	ret = test_h264_crop(strm, &set_rect);

	rts_av_release();

	return RTS_OK;
}
