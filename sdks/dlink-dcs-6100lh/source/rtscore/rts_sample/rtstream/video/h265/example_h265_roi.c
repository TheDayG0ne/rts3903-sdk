/*
 * Realtek Semiconductor Corp.
 *
 * example/example_h265_roi.c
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
#include <time.h>
#include <signal.h>
#include <rtsvideo.h>
#include <rtscamkit.h>
#include <rtsavapi.h>
#include <rts_pthreadpool.h>

struct __dbg_option {
	int isp_id;
	uint32_t width;
	uint32_t height;
	uint32_t fps;
	int rotation;
	char *filename;
};

struct option longopts[] = {
	{"rotate", required_argument, NULL, 'r'},
	{"save", required_argument, NULL, 's'},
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
	fprintf(stdout, "\texample for h265 roi\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_h265_roi");
	fprintf(stdout, " [-s filename] [-r rotation]\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_h265_roi -s roi.h265 -r 0\n");
}

int set_h265_roi(int chnno)
{
	struct rts_av_h265_roi_map *pmap = NULL;
	int i;
	int j;
	int ret = RTS_OK;

	ret = rts_av_query_h265_roi_map(chnno, &pmap);
	if (ret < 0) {
		RTS_ERR("query roi map fail\n");
		return ret;
	}

	for (j = 0; j < pmap->y_ctus / 8; j++) {
		for (i = 0; i < pmap->x_ctus / 8; i++)
			pmap->map[i + j * pmap->x_ctus] = 4;
	}
	for (j = pmap->y_ctus / 8; j < pmap->y_ctus / 4; j++)
		for (i = pmap->x_ctus / 4; i < pmap->x_ctus / 2; i++)
			pmap->map[i + j * pmap->x_ctus] = 2;

	pmap->enable = 1;
	pmap->roi_delta_qp = 3;

	ret = rts_av_set_h265_roi_map(pmap);
	if (ret < 0)
		RTS_ERR("Set roi map fail\n");

	rts_av_release_h265_roi_map(pmap);
	return ret;
}

int cancel_h265_roi(int chnno)
{
	struct rts_av_h265_roi_map *pmap = NULL;
	int i;
	int j;
	int ret = RTS_OK;

	ret = rts_av_query_h265_roi_map(chnno, &pmap);
	if (ret < 0) {
		RTS_ERR("query roi map fail\n");
		return ret;
	}

	for (j = 0; j < pmap->y_ctus; j++) {
		for (i = 0; i < pmap->x_ctus; i++)
			pmap->map[i + j * pmap->x_ctus] = 0;
	}

	pmap->enable = 0;
	pmap->roi_delta_qp = 0;

	ret = rts_av_set_h265_roi_map(pmap);
	if (ret < 0)
		RTS_ERR("Set roi map fail\n");

	rts_av_release_h265_roi_map(pmap);
	return ret;
}

int test_roi_stream(struct __dbg_option *option)
{
	struct rts_isp_attr isp_attr;
	struct rts_h265_attr h265_attr;
	struct rts_av_profile profile;

	FILE *pfile = NULL;
	uint32_t number = 0;
	int isp = -1;
	int h265 = -1;
	int ret;
	int i;

	isp_attr.isp_id = option->isp_id;
	isp_attr.isp_buf_num = 2;
	isp = rts_av_create_isp_chn(&isp_attr);
	if (isp < 0) {
		RTS_ERR("fail to create isp chn, ret = %d\n", isp);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}
	RTS_INFO("isp chn : %d\n", isp);

	profile.fmt = RTS_V_FMT_YUV420SEMIPLANAR;
	profile.video.width = option->width;
	profile.video.height = option->height;
	profile.video.numerator = 1;
	profile.video.denominator = option->fps;
	ret = rts_av_set_profile(isp, &profile);
	if (ret) {
		RTS_ERR("set isp profile fail, ret = %d\n", ret);
		goto exit;
	}

	h265_attr.level = 40;
	h265_attr.tier = 0;
	h265_attr.bps = 1024 * 1024;
	h265_attr.gop = 30;
	h265_attr.rotation = RTS_AV_ROTATION_0;
	h265_attr.mirror = RTS_AV_MIRROR_NO;
	h265 = rts_av_create_h265_chn(&h265_attr);
	if (h265 < 0) {
		RTS_ERR("fail to create h265 chn, ret = %d\n", h265);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}
	RTS_INFO("h265 chn : %d\n", h265);

	ret = rts_av_bind(isp, h265);
	if (ret) {
		RTS_ERR("bind fail, ret %d\n", ret);
		goto exit;
	}

	rts_av_start_recv(h265);

	rts_av_enable_chn(isp);
	rts_av_enable_chn(h265);

	ret = set_h265_roi(h265);
	if (ret) {
		RTS_ERR("fail to set h265 roi, ret %d\n", ret);
		goto exit;
	}
	if (option->filename) {
		RTS_INFO("save to %s\n", option->filename);
		pfile = fopen(option->filename, "wb");
		if (!pfile)
			RTS_ERR("open h265 file %s fail\n", option->filename);
	}

	while (!g_exit) {
		struct rts_av_buffer *buffer = NULL;

		usleep(1000);

		if (rts_av_poll(h265))
			continue;
		if (rts_av_recv(h265, &buffer)) {
			RTS_INFO("buffer->bytesused is %d\n",
					buffer->bytesused);
			continue;
		}

		if (buffer) {
			if (pfile)
				fwrite(buffer->vm_addr, 1,
				       buffer->bytesused, pfile);
			number++;
			rts_av_put_buffer(buffer);
			buffer = NULL;
		}
		if (number == 50) {
			ret = cancel_h265_roi(h265);
			if (ret) {
				RTS_ERR("fail to cancel h265 roi, ret %d\n",
					ret);
				break;
			}
		}
	}

	rts_av_disable_chn(isp);
	rts_av_disable_chn(h265);

	RTS_SAFE_RELEASE(pfile, fclose);

	RTS_INFO("\n");
	RTS_INFO("get %d frames\n", number);
exit:
	if (isp >= 0) {
		rts_av_destroy_chn(isp);
		isp = -1;
	}
	if (h265 >= 0) {
		rts_av_destroy_chn(h265);
		h265 = -1;
	}
	return ret;
}

int main(int argc, char *argv[])
{
	struct __dbg_option option;
	int c;
	int ret;

	if (argc < 2) {
		printf("too few parameter\n");
		printf("use -h to get help info\n");
		return -1;
	}

	rts_set_log_mask(RTS_LOG_MASK_CONS);

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	ret = rts_av_init();
	if (ret)
		return ret;

	option.isp_id = 0;
	option.width = 1280;
	option.height = 720;
	option.fps = 15;
	option.rotation = RTS_AV_ROTATION_0;
	option.filename = NULL;

	while ((c = getopt_long(argc, argv,
				":r:s:h", longopts, NULL)) != -1) {
		switch (c) {
		case 'r':
			option.rotation = (int)strtol(optarg, NULL, 0);
			break;
		case 's':
			option.filename = optarg;
			break;
		case 'h':
			print_help_info();
			return RTS_OK;
		case ':':
			RTS_ERR("required argument : -%c\n", optopt);
			break;
		case '?':
			RTS_ERR("invalid param: -%c\n", optopt);
			break;
		}
	}

	if (option.rotation != RTS_AV_ROTATION_90L &&
		option.rotation != RTS_AV_ROTATION_90R)
		option.rotation = RTS_AV_ROTATION_0;

	test_roi_stream(&option);

	rts_av_release();

	return RTS_OK;
}
