/*
 * Realtek Semiconductor Corp.
 *
 * example/example_h265_crop.c
 *
 * Copyright (C) 2018      Mona Mao<mona_mao@realsil.com>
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
	int h265;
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
	fprintf(stdout, "\texample for h265 crop\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_h265_crop");
	fprintf(stdout, " [-l left] [-t top] [-r rigth] [-b bottom]\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_h265_crop -l 0 -t 0 -r 640 -b 480\n");
}

int create_stream(struct __dbg_strm *strm)
{
	int ret = RTS_OK;
	struct rts_h265_attr h265_attr;
	struct rts_isp_attr isp_attr;
	struct rts_av_profile av_profile_isp;

	isp_attr.isp_id = 0;
	isp_attr.isp_buf_num = 2;
	strm->isp = rts_av_create_isp_chn(&isp_attr);
	if (strm->isp < 0) {
		RTS_ERR("fail to create isp chn, ret = %d\n",
				strm->isp);
		return RTS_RETURN(RTS_E_OPEN_FAIL);
	}

	av_profile_isp.fmt = RTS_V_FMT_YUV420SEMIPLANAR;
	av_profile_isp.video.width = WIDTH;
	av_profile_isp.video.height = HEIGHT;
	av_profile_isp.video.numerator = 1;
	av_profile_isp.video.denominator = 15;

	ret = rts_av_set_profile(strm->isp, &av_profile_isp);
	if (ret) {
		RTS_ERR("set isp profile fail, ret = %d\n", ret);
		goto err;
	}

	h265_attr.level = 40;
	h265_attr.tier = 0;
	h265_attr.bps = 1024 * 1024;
	h265_attr.gop = 30;
	h265_attr.rotation = RTS_AV_ROTATION_0;
	h265_attr.mirror = RTS_AV_MIRROR_NO;
	strm->h265 = rts_av_create_h265_chn(&h265_attr);
	if (strm->h265 < 0) {
		RTS_ERR("fail to create h265 chn, ret = %d\n", strm->h265);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto err;
	}

	ret = rts_av_bind(strm->isp, strm->h265);
	if (ret) {
		RTS_ERR("fail to bind isp and h265, ret %d\n", ret);
		goto err;
	}
	return RTS_OK;
err:
	if (strm->isp >= 0) {
		rts_av_destroy_chn(strm->isp);
		strm->isp = -1;
	}

	if (strm->h265 >= 0) {
		rts_av_destroy_chn(strm->h265);
		strm->h265 = -1;
	}
	return ret;
}

int test_h265_crop(struct __dbg_strm *strm, struct rts_video_h265_crop *crop)
{
	int ret = RTS_OK;
	FILE *pfile = NULL;
	unsigned int key_frame_num = 0;
	struct rts_video_rect get_rect;
	struct rts_av_buffer *buffer = NULL;
	struct rts_video_h265_crop *pcrop;

	RTS_ASSERT(strm);
	RTS_ASSERT(crop);

	if (crop->right > WIDTH || crop->bottom > HEIGHT) {
		RTS_INFO("crop area execced resolution, no crop\n");
		return RTS_OK;
	}

	ret = rts_av_query_h265_crop(strm->h265, &pcrop);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("Failed to query crop\n");
		return ret;
	}

	pcrop->left = crop->left;
	pcrop->top = crop->top;
	pcrop->right = crop->right;
	pcrop->bottom = crop->bottom;
	ret = rts_av_set_h265_crop(pcrop);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("set h265 crop fail,ret = %d\n", ret);
		goto exit;
	}

	RTS_INFO("crop:left = %d,top = %d,right = %d,bottom = %d\n",
		pcrop->left, pcrop->top, pcrop->right, pcrop->bottom);

	ret = rts_av_start_recv(strm->h265);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("start recv fail, ret = %d\n", ret);
		goto exit;
	}

	rts_av_enable_chn(strm->isp);
	rts_av_enable_chn(strm->h265);

	pfile = fopen("crop.h265", "wb");
	while (!g_exit) {
		usleep(1000);
		if (rts_av_poll(strm->h265))
			continue;
		if (rts_av_recv(strm->h265, &buffer))
			continue;
		if (buffer) {
			if (pfile)
				fwrite(buffer->vm_addr, 1,
					buffer->bytesused, pfile);
			rts_av_put_buffer(buffer);
			buffer = NULL;
		}
	}
	RTS_SAFE_RELEASE(pfile, fclose);

exit:
	rts_av_release_h265_crop(pcrop);
	if (strm->h265 >= 0) {
		rts_av_disable_chn(strm->h265);
		rts_av_destroy_chn(strm->h265);
		strm->h265 = -1;
	}
	if (strm->isp >= 0) {
		rts_av_disable_chn(strm->isp);
		rts_av_destroy_chn(strm->isp);
		strm->isp = -1;
	}
	return ret;
}

int main(int argc, char *argv[])
{
	int ret;
	int c;
	struct __dbg_strm strm;
	struct rts_video_h265_crop crop;

	rts_set_log_mask(RTS_LOG_MASK_CONS);

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	ret = rts_av_init();
	if (ret)
		return ret;

	crop.left = 0;
	crop.top = 0;
	crop.right = 320;
	crop.bottom = 240;

	while ((c = getopt_long(argc, argv,
				":hl:t:r:b:", longopts, NULL)) != -1) {
		switch (c) {
		case 'h':
			print_help_info();
			return RTS_OK;
		case 'l':
			crop.left = (uint32_t)strtol(optarg, NULL, 0);
			break;
		case 't':
			crop.top = (uint32_t)strtol(optarg, NULL, 0);
			break;
		case 'r':
			crop.right = (uint32_t)strtol(optarg, NULL, 0);
			break;
		case 'b':
			crop.bottom = (uint32_t)strtol(optarg, NULL, 0);
			break;
		case '?':
			RTS_ERR("invalid param: -%c\n", optopt);
			return -1;
		}
	}

	ret = create_stream(&strm);
	if (ret) {
		RTS_ERR("Failed to create stream\n");
		goto exit;
	}

	test_h265_crop(&strm, &crop);
exit:
	rts_av_release();

	return RTS_OK;
}
