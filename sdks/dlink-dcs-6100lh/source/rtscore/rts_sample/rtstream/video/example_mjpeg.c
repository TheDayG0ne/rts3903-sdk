/*
 * Realtek Semiconductor Corp.
 *
 * example/example_mjpeg.c
 *
 * Copyright (C) 2019      Fei Li<fei_li@apowertec.com>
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
#define NCR_MIN		0x2
#define NCR_MAX		0xf

struct __dbg_strm {
	int isp;
	int jpg;
};

static int g_exit;
static void Termination(int sign)
{
	g_exit = 1;
}

struct option longopts[] = {
	{"compress", required_argument, NULL, 'c'},
	{"help", no_argument, NULL, 'h'},
	{0, 0, 0, 0}
};

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\texample for mjpeg\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_mjpeg [-c compress_rate]\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_mjpeg -c 5\n");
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

struct __dbg_strm create_stream(void)
{
	int ret = -1;
	struct rts_isp_attr isp_attr;
	struct rts_av_profile av_profile_isp;
	struct rts_jpgenc_attr jpg_attr;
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

	strm.jpg = rts_av_create_mjpeg_chn(&jpg_attr);
	if (strm.jpg < 0) {
		RTS_ERR("fail to create jpg chn, ret = %d\n", strm.jpg);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
	}

	ret = rts_av_bind(strm.isp, strm.jpg);
	if (RTS_IS_ERR(ret))
		RTS_ERR("fail to bind isp and jpg, ret %d\n", ret);

	return strm;
}

int test_mjpeg(struct __dbg_strm strm, int ncr)
{
	int ret = -1;
	FILE *pfile = NULL;
	struct rts_video_mjpeg_ctrl *mjpeg_ctrl = NULL;
	struct rts_av_callback cb;

	ret = rts_av_enable_chn(strm.isp);
	ret |= rts_av_enable_chn(strm.jpg);
	if (RTS_IS_ERR(ret)) {
		RTS_INFO("rts_av_enable_chn failed, ret = %d\n", ret);
		goto exit;
	}

	ret = rts_av_query_mjpeg_ctrl(strm.jpg, &mjpeg_ctrl);
	if (RTS_IS_ERR(ret)) {
		RTS_INFO("rts_av_query_mjpeg_ctrl failed, ret = %d\n", ret);
		goto exit;
	}

	if (ncr > NCR_MAX || ncr < NCR_MIN) {
		RTS_INFO("ncr must between 2 and 15!\n");
		return -1;
	}

	mjpeg_ctrl->normal_compress_rate = ncr;

	ret = rts_av_set_mjpeg_ctrl(mjpeg_ctrl);
	if (RTS_IS_ERR(ret)) {
		RTS_INFO("rts_av_set_mjpeg_ctrl failed, ret = %d\n", ret);
		goto exit;
	}

	ret = rts_av_get_mjpeg_ctrl(mjpeg_ctrl);
	if (RTS_IS_ERR(ret)) {
		RTS_INFO("rts_av_get_mjpeg_ctrl failed, ret = %d\n", ret);
		goto exit;
	}

	while (!g_exit) {
		usleep(1000);
		cb.func = mjpeg_cb;
		cb.start = 0;
		cb.times = 1;
		cb.interval = 0;
		cb.type = RTS_AV_CB_TYPE_ASYNC;
		cb.priv = NULL;

		ret = rts_av_set_callback(strm.jpg, &cb, 0);
		if (ret)
			RTS_ERR("set mjpeg callback fail, ret = %d\n",
				ret);
	}

exit:
	rts_av_release_mjpeg_ctrl(mjpeg_ctrl);
	if (strm.jpg >= 0) {
		rts_av_disable_chn(strm.jpg);
		rts_av_destroy_chn(strm.jpg);
		strm.jpg = -1;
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
	int ncr;
	struct __dbg_strm strm;

	rts_set_log_mask(RTS_LOG_MASK_CONS);

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	ret = rts_av_init();
	if (RTS_IS_ERR(ret)) {
		RTS_INFO("rts_av_init failed, ret = %d\n", ret);
		return ret;
	}

	if (argc < 2) {
		printf("need more parameters\n");
		printf("use -h to get help info\n");
		return -1;
	}

	while ((c = getopt_long(argc, argv,
				":hc:", longopts, NULL)) != -1) {
		switch (c) {
		case 'h':
			print_help_info();
			return RTS_OK;
		case 'c':
			ncr = (uint16_t)strtol(optarg, NULL, 0);
			break;
		case '?':
			RTS_ERR("invalid param: -%c\n", optopt);
			return RTS_RETURN(RTS_E_INVALID_ARG);
		default:
			break;
		}
	}

	strm = create_stream();

	ret = test_mjpeg(strm, ncr);
	if (RTS_IS_ERR(ret)) {
		RTS_INFO("test_mjpeg failed, ret = %d\n", ret);
		return ret;
	}

	rts_av_release();

	return RTS_OK;
}
