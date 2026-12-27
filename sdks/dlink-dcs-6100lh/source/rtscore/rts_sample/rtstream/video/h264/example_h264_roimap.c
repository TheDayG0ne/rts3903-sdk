/*
 * Realtek Semiconductor Corp.
 *
 * example_av.c
 *
 * Copyright (C) 2017      Ming Qian<ming_qian@realsil.com.cn>
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <getopt.h>
#include <time.h>
#include <signal.h>
#include <rtscamkit.h>
#include <rtsavapi.h>
#include <rtsvideo.h>
#include <pthread.h>

struct __dbg_option {
	int isp_id;
	uint32_t width;
	uint32_t height;
	uint32_t fps;
	int rotation;
	char *filename;
	uint32_t number;
};

struct option longopts[] = {
	{"rotate", required_argument, NULL, 'r'},
	{"save", required_argument, NULL, 's'},
	{"number", required_argument, NULL, 'n'},
	{0, 0, 0, 0}
};

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\texample for h264 roimap\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_h264_roimap");
	fprintf(stdout, " [-r rotate] [-s save] [-n number]\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_h264_roimap -r 0 -s out.h264 -n 100\n");
}

static int g_exit;
static void Termination(int sign)
{
	g_exit = 1;
}

static int cancel_roi_map(struct rts_av_h1_roi_map *roimap)
{
	int i, j;

	if (!roimap)
		return -1;

	roimap->roi_map_enable = 0;
	roimap->qp_offset[0] = 0;
	roimap->qp_offset[1] = 0;
	roimap->qp_offset[2] = 0;

	for (i = 0; i < roimap->y_mbs; i++) {
		for (j = 0; j < roimap->x_mbs; j++)
			*(roimap->map + i * roimap->x_mbs + j) = 0;
	}

	return rts_av_set_h264_roi_map(roimap);
}

static void *update_roimap(void *arg)
{
	int i = 0, j = 0;
	int offset_mb = 0;
	struct rts_av_h1_roi_map *p_h264_roimap;
	int qp_offset_index = 0;
	int x_start_mb = 0, y_start_mb = 0;
	int x_end_mb = 0, y_end_mb = 0;
	int x1 = 0, x2 = 0, y1 = 0, y2 = 0;
	int h264 = -1;
	int ret = 0;
	int num = 0;

	if (!arg) {
		RTS_ERR("invalided argument\n");
		goto exit;
	}

	h264 = *((int *)arg);
	RTS_INFO("print h264 id = %d\n", h264);

	rts_av_query_h264_roi_map(h264, &p_h264_roimap);
	if (!p_h264_roimap) {
		RTS_ERR("get h264 roi map failed\n");
		goto exit;
	}
	RTS_INFO("mb %dx%d width height %d %d\n",
			p_h264_roimap->x_mbs, p_h264_roimap->y_mbs,
			p_h264_roimap->mb_width, p_h264_roimap->mb_height);
	if (!p_h264_roimap->x_mbs ||
		!p_h264_roimap->y_mbs ||
		!p_h264_roimap->mb_width ||
		!p_h264_roimap->mb_height) {

		RTS_ERR("mb info error!\n");
		goto exit;
	}

	RTS_INFO("enable = %d\n", p_h264_roimap->roi_map_enable);
	RTS_INFO("qp[3] = %d %d %d\n",
			p_h264_roimap->qp_offset[0],
			p_h264_roimap->qp_offset[1],
			p_h264_roimap->qp_offset[2]);

	while (!g_exit) {

		usleep(30 * 1000);

		if (num < 50) {
			p_h264_roimap->roi_map_enable = 1;
			p_h264_roimap->qp_offset[0] = -5;
			p_h264_roimap->qp_offset[1] = -7;
			p_h264_roimap->qp_offset[2] = -15;

			qp_offset_index = 3;
			x1 = 2;
			x2 = 390;
			y1 = 2;
			y2 = 40;

			x_start_mb = x1 / p_h264_roimap->mb_width;
			y_start_mb = y1 / p_h264_roimap->mb_height;
			x_end_mb = (x2 + p_h264_roimap->mb_width - 1) /
				p_h264_roimap->mb_width;
			y_end_mb = (y2 + p_h264_roimap->mb_height - 1) /
				p_h264_roimap->mb_height;

			if (x_end_mb > p_h264_roimap->x_mbs ||
				y_end_mb > p_h264_roimap->y_mbs) {
				RTS_ERR("param out of range\n");
				break;
			}

			for (i = y_start_mb; i < y_end_mb; i++) {
				for (j = x_start_mb; j < x_end_mb; j++) {
					offset_mb =
						i * p_h264_roimap->x_mbs + j;
					*(p_h264_roimap->map + offset_mb) =
						qp_offset_index;
				}
			}

			qp_offset_index = 2;
			for (i = p_h264_roimap->y_mbs / 4;
				i < p_h264_roimap->y_mbs / 2; i++) {
				for (j = 0; j < p_h264_roimap->x_mbs / 2;
					j++) {
					offset_mb =
						i * p_h264_roimap->x_mbs + j;
					*(p_h264_roimap->map + offset_mb) =
						qp_offset_index;
				}
			}

			qp_offset_index = 1;
			for (i = p_h264_roimap->y_mbs / 2;
				i < p_h264_roimap->y_mbs; i++) {
				for (j = p_h264_roimap->x_mbs / 2;
					j < p_h264_roimap->x_mbs; j++) {
					offset_mb =
						i * p_h264_roimap->x_mbs + j;
					*(p_h264_roimap->map + offset_mb) =
						qp_offset_index;
				}
			}

			/*we can update roi map every frame*/
			ret = rts_av_set_h264_roi_map(p_h264_roimap);
			if (ret) {
				RTS_ERR("set h264 roi map fail, ret = %d\n",
						ret);
				break;
			}
		} else if (num == 50) {
			ret = cancel_roi_map(p_h264_roimap);
			if (ret) {
				RTS_ERR("cancel h264 roi map fail, ret = %d\n",
						ret);
				break;
			}
		}
		num++;
	}

	rts_av_release_h264_roi_map(p_h264_roimap);
exit:
	RTS_INFO("quit roimap update thread\n");
	return NULL;
}

int test_stream(struct __dbg_option *option)
{
	struct rts_isp_attr isp_attr;
	struct rts_h264_attr h264_attr;
	struct rts_av_profile profile;
	FILE *pfile = NULL;
	uint32_t number = 0;
	int isp = -1;
	int h264 = -1;
	int ret;
	pthread_t tid;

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

	h264_attr.level = H264_LEVEL_4;
	h264_attr.qp = -1;
	h264_attr.bps = 2 * 1024 * 1024;
	h264_attr.gop = 30;
	h264_attr.videostab = 0;
	h264_attr.rotation = option->rotation;
	h264 = rts_av_create_h264_chn(&h264_attr);
	if (h264 < 0) {
		RTS_ERR("fail to create h264 chn, ret = %d\n", h264);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}
	RTS_INFO("h264 chn : %d\n", h264);

	ret = rts_av_bind(isp, h264);
	if (ret) {
		RTS_ERR("fail to bind isp and h264, ret %d\n", ret);
		goto exit;
	}

	rts_av_enable_chn(isp);
	rts_av_enable_chn(h264);

	pthread_create(&tid, NULL, update_roimap, &h264);

	rts_av_start_recv(h264);

	if (option->filename) {
		RTS_INFO("save to %s\n", option->filename);
		pfile = fopen(option->filename, "wb");
		if (!pfile)
			RTS_ERR("open h264 file %s fail\n", option->filename);
	}

	while (!g_exit) {
		struct rts_av_buffer *buffer = NULL;

		usleep(1000);


		if (rts_av_poll(h264))
			continue;
		if (rts_av_recv(h264, &buffer))
			continue;

		if (buffer) {
			if (pfile)
				fwrite(buffer->vm_addr, 1,
				       buffer->bytesused, pfile);
			/*
			 *RTS_INFO("frame size %d\n", buffer->bytesused);
			 */
			number++;
			rts_av_put_buffer(buffer);
		}
		if (option->number && number >= option->number)
			break;
	}

	rts_av_disable_chn(isp);
	rts_av_disable_chn(h264);

	RTS_SAFE_RELEASE(pfile, fclose);

	RTS_INFO("\n");
	RTS_INFO("get %d frames\n", number);

	g_exit = 1;
	pthread_join(tid, NULL);

exit:
	if (isp >= 0) {
		rts_av_destroy_chn(isp);
		isp = -1;
	}
	if (h264 >= 0) {
		rts_av_destroy_chn(h264);
		h264 = -1;
	}

	return ret;
}

int main(int argc, char *argv[])
{
	struct __dbg_option option;
	int c;
	int ret;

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
	option.number = 0;

	if (argc < 2) {
		printf("need more parameters\n");
		printf("use -h to get help info\n");
		return -1;
	}

	while ((c = getopt_long(argc, argv, ":hr:s:n:",
					longopts, NULL)) != -1) {
		switch (c) {
		case 'h':
			print_help_info();
			return RTS_OK;
		case 'r':
			option.rotation = (int)strtol(optarg, NULL, 0);
			break;
		case 's':
			option.filename = optarg;
			break;
		case 'n':
			option.number = (uint32_t)strtol(optarg, NULL, 0);
			break;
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

	test_stream(&option);

	rts_av_release();

	return RTS_OK;
}
