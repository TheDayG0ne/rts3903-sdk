/*!
 * Realtek Semiconductor Corp.
 *
 * example/example_h265_ctrl.c
 *
 * Copyright (C) 2018      Mona Mao<mona_mao@realsil.com.cn>
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <getopt.h>
#include <sys/time.h>
#include <signal.h>
#include <string.h>
#include <rtscamkit.h>
#include <rtsavapi.h>
#include <rtsvideo.h>

static int g_exit;

static void Termination(int sign)
{
	g_exit = 1;
}

static int refresh_h265_ctrl(struct rts_video_h265_ctrl *ctrl)
{
	int ret;

	ret = rts_av_get_h265_ctrl(ctrl);
	if (ret) {
		RTS_ERR("set h265 ctrl fail, ret = %d\n", ret);
		return RTS_RETURN(RTS_E_GET_FAIL);
	}

	RTS_INFO("gop_mode = %d, bitrate_mode = %d\n",
		ctrl->gop_mode, ctrl->bitrate_mode);

	ctrl->bitrate_mode = RTS_BITRATE_MODE_C_VBR;
	ctrl->min_bitrate = 1024 * 1024;
	ctrl->max_bitrate = 2 * 1024 * 1024;
	ctrl->gop_mode = RTS_GOP_MODE_SP;
	ctrl->gop = 100;
	ctrl->super_p_period = 40;

	ctrl->cu_level_rc_enable = 0;
	ctrl->hvs_qp_enable = 1;
	ctrl->hvs_qp_scale = 3;

	ret = rts_av_set_h265_ctrl(ctrl);
	if (ret) {
		RTS_ERR("set h265 ctrl fail, ret = %d\n", ret);
		return RTS_RETURN(RTS_E_SET_FAIL);
	}

	/**
	 * get check whether the new value is set or not,
	 * no need in actual use
	 */
	ret = rts_av_get_h265_ctrl(ctrl);
	if (ret) {
		RTS_ERR("set h265 ctrl fail, ret = %d\n", ret);
		return RTS_RETURN(RTS_E_GET_FAIL);
	}

	RTS_INFO("after refresh:\n");
	RTS_INFO("gop_mode = %d, bitrate_mode = %d, gop=%d\n",
		ctrl->gop_mode, ctrl->bitrate_mode, ctrl->gop);
	RTS_INFO("min bitrate:%d, max bitrate:%d, super_p_period:%d\n",
		ctrl->min_bitrate, ctrl->max_bitrate, ctrl->super_p_period);
	RTS_INFO("cu_level_rc_enable:%d, hvs_qp_enable:%d, hvs_qp_scale:%d\n",
			ctrl->cu_level_rc_enable, ctrl->hvs_qp_enable,
			ctrl->hvs_qp_scale);
	return ret;
}

int main(int argc, char *argv[])
{
	struct rts_av_profile profile;
	struct rts_isp_attr isp_attr;
	struct rts_h265_attr h265_attr;
	struct rts_video_h265_ctrl *ctrl = NULL;

	FILE *pfile = NULL;
	int isp = -1;
	int h265 = -1;
	int ret;
	int number = 0;


	rts_set_log_mask(RTS_LOG_MASK_CONS);

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	ret = rts_av_init();
	if (ret) {
		RTS_ERR("rts_av_init fail\n");
		return ret;
	}

	isp_attr.isp_id = 0;
	isp_attr.isp_buf_num = 2;
	isp = rts_av_create_isp_chn(&isp_attr);
	if (isp < 0) {
		RTS_ERR("fail to create isp chn, ret = %d\n", isp);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}

	RTS_INFO("isp chnno:%d\n", isp);

	profile.fmt = RTS_V_FMT_YUV420SEMIPLANAR;
	profile.video.width = 1280;
	profile.video.height = 720;
	profile.video.numerator = 1;
	profile.video.denominator = 15;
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
	RTS_INFO("h265 chnno:%d\n", h265);

	ret = rts_av_query_h265_ctrl(h265, &ctrl);
	if (ret) {
		RTS_ERR("query h265 ctrl fail, ret = %d\n", ret);
		return ret;
	}

	ctrl->bitrate_mode = RTS_BITRATE_MODE_CBR;
	ctrl->gop_mode = RTS_GOP_MODE_NORMAL;

	ret = rts_av_set_h265_ctrl(ctrl);
	if (ret) {
		RTS_ERR("set h265 ctrl fail, ret = %d\n", ret);
		goto exit;
	}

	ret = rts_av_bind(isp, h265);
	if (ret) {
		RTS_ERR("fail to bind isp and h265, ret %d\n", ret);
		goto exit;
	}

	ret = rts_av_start_recv(h265);
	if (ret) {
		RTS_ERR("start recv h265 fail, ret = %d\n", ret);
		goto exit;
	}

	ret = rts_av_enable_chn(isp);
	if (ret) {
		RTS_ERR("enable isp fail, ret = %d\n", ret);
		goto exit;
	}

	ret = rts_av_enable_chn(h265);
	if (ret) {
		RTS_ERR("enable h265 fail, ret = %d\n", ret);
		goto exit;
	}

	RTS_INFO("save to ctrl.h265\n");
	pfile = fopen("ctrl.h265", "wb");
	if (!pfile)
		RTS_ERR("open h265 file ctrl.h265 fail\n");

	while (!g_exit) {
		struct rts_av_buffer *buffer = NULL;

		usleep(1000);

		if (rts_av_poll(h265))
			continue;
		if (rts_av_recv(h265, &buffer))
			continue;

		if (buffer) {
			fwrite(buffer->vm_addr, 1,
				buffer->bytesused, pfile);
			number++;
			rts_av_put_buffer(buffer);
		}

		if (number == 60) {
			ret = refresh_h265_ctrl(ctrl);
			if (RTS_IS_ERR(ret))
				goto exit;
		}
	}

	RTS_INFO("get %d frames\n", number);

	rts_av_disable_chn(isp);
	rts_av_disable_chn(h265);

exit:
	RTS_SAFE_RELEASE(ctrl, rts_av_release_h265_ctrl);

	if (isp >= 0) {
		rts_av_destroy_chn(isp);
		isp = -1;
	}
	if (h265 >= 0) {
		rts_av_destroy_chn(h265);
		h265 = -1;
	}

	rts_av_release();

	return ret;
}
