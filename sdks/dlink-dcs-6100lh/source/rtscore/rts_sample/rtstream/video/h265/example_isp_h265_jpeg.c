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
	fprintf(stdout, "\texample for isp_h265_jpeg\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_isp_h265_jpeg");
	fprintf(stdout, " [-r angle] [-s file] [-n frame]\n");
	fprintf(stdout, "\tr--angle of rotation\n");
	fprintf(stdout, "\ts--file name\n");
	fprintf(stdout, "\tn--frame of isp\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_isp_h265_jpeg -r 1 -s test.h265 -n 300\n");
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
	struct rts_h265_attr h265_attr;
	struct rts_jpgenc_attr jpg_attr;
	struct rts_av_profile profile;
	struct rts_av_callback cb;

	FILE *pfile = NULL;
	uint32_t number = 0;
	int isp = -1;
	int h265 = -1;
	int jpg = -1;
	int ret;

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
	h265 = rts_av_create_h265_chn(&h265_attr);
	if (h265 < 0) {
		RTS_ERR("fail to create h265 chn, ret = %d\n", h265);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}
	RTS_INFO("h265 chn : %d\n", h265);

	jpg_attr.rotation = option->rotation;
	jpg = rts_av_create_mjpeg_chn(&jpg_attr);
	if (jpg < 0) {
		RTS_ERR("fail to create jpg chn, ret = %d\n", jpg);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}
	RTS_INFO("jpg chn : %d\n", jpg);

	ret = rts_av_bind(isp, h265);
	if (ret) {
		RTS_ERR("fail to bind isp and h265, ret %d\n", ret);
		goto exit;
	}

	ret = rts_av_bind(isp, jpg);
	if (ret) {
		RTS_ERR("fail to bind isp and mjpeg, ret %d\n", ret);
		goto exit;
	}

	rts_av_enable_chn(isp);
	rts_av_enable_chn(h265);
	rts_av_enable_chn(jpg);

	rts_av_start_recv(h265);

	if (option->filename) {
		RTS_INFO("save to %s\n", option->filename);
		pfile = fopen(option->filename, "wb");
		if (!pfile)
			RTS_ERR("open h265 file %s fail\n", option->filename);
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

		if (rts_av_poll(h265))
			continue;
		if (rts_av_recv(h265, &buffer))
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
	rts_av_disable_chn(h265);
	rts_av_disable_chn(jpg);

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
