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
	{"help", no_argument, NULL, 'h'},
	{0, 0, 0, 0}
};

static int g_snapshot;
static int g_exit;
static void Termination(int sign)
{
	g_exit = 1;
}

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\texample for isp_h264_jpeg\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_isp_h264_jpeg");
	fprintf(stdout, " [-r angle] [-s file] [-n frame]\n");
	fprintf(stdout, "\tr--angle of rotation\n");
	fprintf(stdout, "\ts--file name\n");
	fprintf(stdout, "\tn--frame of isp\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_isp_h264_jpeg -r 1 -s test.h264 -n 300\n");
}


/* VBR sample code */
int set_video_VBR_mode(int h264_ch)
{
	struct rts_video_h264_ctrl *h264_ctl = NULL;
	int ret;

	ret = rts_av_query_h264_ctrl(h264_ch, &h264_ctl);
	if (h264_ctl == NULL)
		return -1;
	rts_av_get_h264_ctrl(h264_ctl);

	if (!ret) {
		h264_ctl->bitrate_mode = RTS_BITRATE_MODE_VBR;
		/* (high) 30 to 50 (low) */
		h264_ctl->qp =
				h264_ctl->max_qp =
						h264_ctl->min_qp = 30;

		fprintf(stdout, "set H264 to VBR QP: %d\n", h264_ctl->qp);

		rts_av_set_h264_ctrl(h264_ctl);
		rts_av_release_h264_ctrl(h264_ctl);
	}

	return 0;
}

/* CVBR sample code */
int set_video_CVBR_mode(int h264_ch)
{
	struct rts_video_h264_ctrl *h264_ctl = NULL;
	int ret;

	ret = rts_av_query_h264_ctrl(h264_ch, &h264_ctl);
	if (h264_ctl == NULL)
		return -1;
	rts_av_get_h264_ctrl(h264_ctl);

	if (!ret) {
		h264_ctl->bitrate_mode = RTS_BITRATE_MODE_C_VBR;

		h264_ctl->max_bitrate = 3 * 1024 * 1024;
		h264_ctl->min_bitrate = 512 * 1024;

		fprintf(stdout, "set H264 to CVBR mode.\n");
		rts_av_set_h264_ctrl(h264_ctl);
		rts_av_release_h264_ctrl(h264_ctl);
	}

	return 0;
}

int save_mjpeg(uint8_t *pdata, uint32_t length)
{
	static uint64_t index;
	char filename[64];
	FILE *pfile = NULL;

	snprintf(filename, sizeof(filename), "%lld.jpg", index++);

	pfile = fopen(filename, "wb");
	if (!pfile) {
		RTS_ERR("open %s fail\n", filename);
		return RTS_RETURN(RTS_E_OPEN_FAIL);
	}

	fwrite(pdata, 1, length, pfile);

	RTS_SAFE_RELEASE(pfile, fclose);

	return RTS_OK;
}

void mjpeg_cb(void *priv, struct rts_av_profile *profile,
	      struct rts_av_buffer *buffer)
{
	save_mjpeg(buffer->vm_addr, buffer->bytesused);
}

void Snapshot(int sig)
{
	g_snapshot = 1;
}

int test_stream(struct __dbg_option *option)
{
	struct rts_isp_attr isp_attr;
	struct rts_h264_attr h264_attr;
	struct rts_jpgenc_attr jpg_attr;
	struct rts_av_profile profile;
	struct rts_av_callback cb;
	int ret = RTS_OK;

	FILE *pfile = NULL;
	uint32_t number = 0;
	int isp = -1;
	int h264 = -1;
	int jpg = -1;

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

	jpg_attr.rotation = option->rotation;
	jpg = rts_av_create_mjpeg_chn(&jpg_attr);
	if (jpg < 0) {
		RTS_ERR("fail to create jpg chn, ret = %d\n", jpg);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}
	RTS_INFO("jpg chn : %d\n", jpg);

	ret = rts_av_bind(isp, h264);
	if (ret) {
		RTS_ERR("fail to bind isp and h264, ret %d\n", ret);
		goto exit;
	}

	ret = rts_av_bind(isp, jpg);
	if (ret) {
		RTS_ERR("fail to bind isp and mjpeg, ret %d\n", ret);
		goto exit;
	}

	/* VBR/CVBR example
	 * set_video_CVBR_mode(h264);
	 * set_video_VBR_mode(h264);
	 */

	rts_av_enable_chn(isp);
	rts_av_enable_chn(h264);
	rts_av_enable_chn(jpg);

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

		if (g_snapshot) {
			g_snapshot = 0;
			RTS_INFO("snapshot\n");
			cb.func = mjpeg_cb;
			cb.start = 0;
			cb.times = 1;
			cb.interval = 0;
			cb.type = RTS_AV_CB_TYPE_ASYNC;
			cb.priv = NULL;

			ret = rts_av_set_callback(jpg, &cb, 0);
			if (ret)
				RTS_ERR("set mjpeg callback fail, ret = %d\n",
					ret);
		}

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
	rts_av_disable_chn(jpg);

	RTS_SAFE_RELEASE(pfile, fclose);

	RTS_INFO("\n");
	RTS_INFO("get %d frames\n", number);
exit:

	if (isp >= 0) {
		rts_av_destroy_chn(isp);
		isp = -1;
	}
	if (h264 >= 0) {
		rts_av_destroy_chn(h264);
		h264 = -1;
	}
	if (jpg >= 0) {
		rts_av_destroy_chn(jpg);
		jpg = -1;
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
	signal(SIGALRM, Snapshot);

	RTS_INFO("send SIGIO(%d) to snapshot\n", SIGALRM);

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

	while ((c = getopt_long(argc, argv,
				":r:s:hn:", longopts, NULL)) != -1) {
		switch (c) {
		case 'r':
			option.rotation = (int)strtol(optarg, NULL, 0);
			break;
		case 's':
			option.filename = optarg;
			break;
		case 'n':
			option.number = (uint32_t)strtol(optarg, NULL, 0);
			break;
		case 'h':
			print_help_info();
			return RTS_OK;
		case ':':
			RTS_ERR("required argument : -%c\n", optopt);
			break;
		case '?':
			RTS_ERR("invalid param: -%c\n", optopt);
			return -1;
		}
	}

	if (option.rotation != RTS_AV_ROTATION_90L &&
	    option.rotation != RTS_AV_ROTATION_90R)
		option.rotation = RTS_AV_ROTATION_0;

	test_stream(&option);

	rts_av_release();

	return RTS_OK;
}
