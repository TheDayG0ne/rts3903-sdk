/*!
 * Realtek Semiconductor Corp.
 *
 * test/ctrl_isp/test_ctrl_isp.c
 *
 * Copyright (C) 2016      Ming Qian<ming_qian@realsil.com.cn>
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <getopt.h>
#include <signal.h>
#include <rtsisp.h>
#include <rtscamkit.h>
#include <rtsavapi.h>
#include <rtsvideo.h>
#include <rts_pthreadpool.h>

struct option longopts[] = {
	{"brightness", required_argument, NULL, 'b'},
	{"saturation", required_argument, NULL, 's'},
	{"gamma", required_argument, NULL, 'g'},
	{"contrast", required_argument, NULL, 'c'},
	{"sharpness", required_argument, NULL, 'n'},
	{"mirror", required_argument, NULL, 'm'},
	{"flip", required_argument, NULL, 'f'},
	{"pwr_fruquency", required_argument, NULL, 'p'},
	{"ir_mode", required_argument, NULL, 'i'},
	{"gray_mode", required_argument, NULL, 'y'},
	{"wdr_mode", required_argument, NULL, 'w'},
	{"wdr_level", required_argument, NULL, 'v'},
	{"roll", required_argument, NULL, 'r'},
	{"3dnr", required_argument, NULL, '3'},
	{"dehaze", required_argument, NULL, 'd'},
	{"ldc", required_argument, NULL, 'l'},
	{"noise_reduction", required_argument, NULL, 'o'},
	{"detail_enhancement", required_argument, NULL, 't'},
	{"help", no_argument, NULL, 'h'},
	{"enc", no_argument, NULL, 'e'},
	{0, 0, 0, 0}
};

struct ctrl_option {
	int id;
	int value;
};

enum {
	RTS_ENC_H264 = 0,
	RTS_ENC_H265,
};

static int rts_enc_type = -1;
char rts_enc_name[10];

static int g_exit;

static void Termination(int sign)
{
	g_exit = 1;
}

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\texample for isp_ctrl\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_isp_ctrl -e h264/h265 [COMMAND] [VALUE]\n");
	fprintf(stdout, "\te--enc(h264 h265)\n");
	fprintf(stdout, "\tb--brightness\n");
	fprintf(stdout, "\ts--saturation\n");
	fprintf(stdout, "\tg--gamma\n");
	fprintf(stdout, "\tc--contrast\n");
	fprintf(stdout, "\tn--sharpness\n");
	fprintf(stdout, "\tm--mirror\n");
	fprintf(stdout, "\tf--flip\n");
	fprintf(stdout, "\tp--pwr_fruquency\n");
	fprintf(stdout, "\ti--ir_mode\n");
	fprintf(stdout, "\ty--gray_mode\n");
	fprintf(stdout, "\tw--wdr_mode\n");
	fprintf(stdout, "\tv--wdr_level\n");
	fprintf(stdout, "\tr--roll\n");
	fprintf(stdout, "\t3--3dnr\n");
	fprintf(stdout, "\td--dehaze\n");
	fprintf(stdout, "\tl--ldc\n");
	fprintf(stdout, "\to--noise_reduction\n");
	fprintf(stdout, "\tt--detail_enhancement\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_isp_ctrl -f 1\n");
}

static int get_valid_value(int id, int value, struct rts_video_control *ctrl)
{
	int tvalue = value;

	if (value < ctrl->minimum)
		tvalue = ctrl->minimum;
	if (value > ctrl->maximum)
		tvalue = ctrl->maximum;
	if ((value - ctrl->minimum) % ctrl->step)
		tvalue = value - (value - ctrl->minimum) % ctrl->step;

	return tvalue;
}

/**
 * we can get the following attributes:
 * brightness, saturation, gamma, contrast, sharpness, mirror, flip, etc
 * all in this pattern
 */
static int test_get_attr(uint32_t id)
{
	struct rts_video_control ctrl;
	int ret;

	ret = rts_av_get_isp_ctrl(id, &ctrl);
	if (ret) {
		RTS_ERR("get isp attr fail, ret = %d\n", ret);
		return ret;
	}
	RTS_INFO("%s min = %d, max = %d, step = %d, default = %d, cur = %d\n",
		 ctrl.name, ctrl.minimum, ctrl.maximum,
		 ctrl.step, ctrl.default_value, ctrl.current_value);

	return RTS_OK;
}

/**
 * we can set the following attributes:
 * brightness, saturation, gamma, contrast, sharpness, mirror, flip, etc
 * all in this pattern
 */
static int test_set_attr(uint32_t id, int value)
{
	struct rts_video_control ctrl;
	int ret;

	ret = rts_av_get_isp_ctrl(id, &ctrl);
	if (ret) {
		RTS_ERR("get isp attr fail, ret = %d\n", ret);
		return ret;
	}
	value = get_valid_value(id, value, &ctrl);

	RTS_INFO("%s min = %d, max = %d, step = %d, default = %d, cur = %d\n",
		 ctrl.name, ctrl.minimum, ctrl.maximum,
		 ctrl.step, ctrl.default_value, ctrl.current_value);

	ctrl.current_value = value;
	ret = rts_av_set_isp_ctrl(id, &ctrl);
	if (ret) {
		RTS_ERR("set isp attr fail, ret = %d\n", ret);
		return ret;
	}

	/**
	 * get check whether the new value is set or not,
	 * no need in actual use
	 */
	ret = rts_av_get_isp_ctrl(id, &ctrl);
	if (ret) {
		RTS_ERR("get isp attr fail, ret = %d\n", ret);
		return ret;
	}
	RTS_INFO("%s min = %d, max = %d, step = %d, default = %d, cur = %d\n",
		 ctrl.name, ctrl.minimum, ctrl.maximum,
		 ctrl.step, ctrl.default_value, ctrl.current_value);

	return RTS_OK;
}

static void isp_ctrl(void *arg)
{
	struct ctrl_option ctrlopt;

	ctrlopt = *((struct ctrl_option *)arg);

	test_get_attr(ctrlopt.id);
	test_set_attr(ctrlopt.id, ctrlopt.value);

	while (!g_exit)
		usleep(1000);

	RTS_INFO("quit isp control thread\n");
}

int create_h264_encode_chn(void)
{
	struct rts_h264_attr h264_attr;

	h264_attr.level = H264_LEVEL_4;
	h264_attr.qp = -1;
	h264_attr.bps = 2 * 1024 * 1024;
	h264_attr.gop = 30;
	h264_attr.videostab = 0;
	h264_attr.rotation = RTS_AV_ROTATION_0;

	return rts_av_create_h264_chn(&h264_attr);
}

int create_h265_encode_chn(void)
{
	struct rts_h265_attr h265_attr;

	h265_attr.level = 40;
	h265_attr.tier = 0;
	h265_attr.bps = 1024 * 1024;
	h265_attr.gop = 25;
	h265_attr.rotation = RTS_AV_ROTATION_0;

	return rts_av_create_h265_chn(&h265_attr);
}

int create_encode_chn(void)
{
	if (rts_enc_type == RTS_ENC_H264)
		return create_h264_encode_chn();
	else if (rts_enc_type == RTS_ENC_H265)
		return create_h265_encode_chn();

	return -1;
}

int test_stream(struct ctrl_option ctrlopt)
{
	struct rts_isp_attr isp_attr;
	struct rts_h264_attr h264_attr;
	struct rts_av_profile profile;
	PthreadPool tpool = NULL;

	FILE *pfile = NULL;
	uint32_t number = 0;
	int isp = -1;
	int enc_chn = -1;
	int ret;
	char filename[128];

	isp_attr.isp_id = 0;
	isp_attr.isp_buf_num = 2;
	isp = rts_av_create_isp_chn(&isp_attr);
	if (isp < 0) {
		RTS_ERR("fail to create isp chn, ret = %d\n", isp);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}
	RTS_INFO("isp chn : %d\n", isp);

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

	enc_chn = create_encode_chn();
	if (enc_chn < 0) {
		RTS_ERR("fail to create %s chn, ret = %d\n",
				rts_enc_name, enc_chn);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}
	RTS_INFO("%s chn : %d\n", rts_enc_name, enc_chn);

	ret = rts_av_bind(isp, enc_chn);
	if (ret) {
		RTS_ERR("fail to bind isp and h264, ret %d\n", ret);
		goto exit;
	}

	rts_av_enable_chn(isp);
	rts_av_enable_chn(enc_chn);

	tpool = rts_pthreadpool_init(1);
	if (!tpool) {
		ret = -1;
		goto exit;
	}
	rts_pthreadpool_add_task(tpool, isp_ctrl, &ctrlopt, NULL);

	rts_av_start_recv(enc_chn);

	sprintf(filename, "ispctrl_out.%s", rts_enc_name);
	RTS_INFO("save to %s\n", filename);
	pfile = fopen(filename, "wb");
	if (!pfile)
		RTS_ERR("open file %s fail\n", filename);

	while (!g_exit) {
		struct rts_av_buffer *buffer = NULL;

		usleep(1000);

		if (rts_av_poll(enc_chn))
			continue;
		if (rts_av_recv(enc_chn, &buffer))
			continue;

		if (buffer) {
			fwrite(buffer->vm_addr, 1,
			       buffer->bytesused, pfile);
			number++;
			rts_av_put_buffer(buffer);
		}
	}

	rts_av_disable_chn(isp);
	rts_av_disable_chn(enc_chn);

	RTS_SAFE_RELEASE(pfile, fclose);

	RTS_INFO("\n");
	RTS_INFO("get %d frames\n", number);
exit:

	RTS_SAFE_RELEASE(tpool, rts_pthreadpool_destroy);
	if (isp >= 0) {
		rts_av_destroy_chn(isp);
		isp = -1;
	}
	if (enc_chn >= 0) {
		rts_av_destroy_chn(enc_chn);
		enc_chn = -1;
	}

	return ret;
}

int main(int argc, char *argv[])
{
	int c;
	int id = 0;
	int value = 0;
	int ret = 0;
	struct ctrl_option ctrlopt;

	if (argc < 2) {
		printf("too few parameter\n");
		printf("use -h to get help info\n");
		return -1;
	}

	rts_set_log_ident("");
	rts_set_log_mask(RTS_LOG_MASK_CONS);

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	ret = rts_av_init();
	if (ret) {
		RTS_ERR("rts_av_init fail\n");
		return ret;
	}

	while ((c = getopt_long(argc, argv,
				":hb:s:g:c:n:m:f:p:i:y:w:v:r:3:d:l:o:t:e:",
				longopts, NULL)) != -1) {
		switch (c) {
		case 'b':
			id = RTS_VIDEO_CTRL_ID_BRIGHTNESS;
			break;
		case 's':
			id = RTS_VIDEO_CTRL_ID_SATURATION;
			break;
		case 'g':
			id = RTS_VIDEO_CTRL_ID_GAMMA;
			break;
		case 'c':
			id = RTS_VIDEO_CTRL_ID_CONTRAST;
			break;
		case 'n':
			id = RTS_VIDEO_CTRL_ID_SHARPNESS;
			break;
		case 'm':
			id = RTS_VIDEO_CTRL_ID_MIRROR;
			break;
		case 'f':
			id = RTS_VIDEO_CTRL_ID_FLIP;
			break;
		case 'p':
			id = RTS_VIDEO_CTRL_ID_PWR_FREQUENCY;
			break;
		case 'i':
			id = RTS_VIDEO_CTRL_ID_IR_MODE;
			break;
		case 'y':
			id = RTS_VIDEO_CTRL_ID_GRAY_MODE;
			break;
		case 'w':
			id = RTS_VIDEO_CTRL_ID_WDR_MODE;
			break;
		case 'v':
			id = RTS_VIDEO_CTRL_ID_WDR_LEVEL;
			break;
		case 'r':
			id = RTS_VIDEO_CTRL_ID_ROLL;
			break;
		case '3':
			id = RTS_VIDEO_CTRL_ID_3DNR;
			break;
		case 'd':
			id = RTS_VIDEO_CTRL_ID_DEHAZE;
			break;
		case 'l':
			id = RTS_VIDEO_CTRL_ID_LDC;
			break;
		case 'o':
			id = RTS_VIDEO_CTRL_ID_NOISE_REDUCTION;
			break;
		case 't':
			id = RTS_VIDEO_CTRL_ID_DETAIL_ENHANCEMENT;
			break;
		case 'h':
			print_help_info();
			return RTS_OK;
		case 'e':
			if (strcmp(optarg, "h264") == 0) {
				rts_enc_type = RTS_ENC_H264;
			} else if (strcmp(optarg, "h265") == 0) {
				rts_enc_type = RTS_ENC_H265;
			} else {
				fprintf(stdout, "error encode type: %s\n",
						optarg);
				return RTS_OK;
			}
			snprintf(rts_enc_name, sizeof(rts_enc_name),
				"%s", optarg);
			break;
		case ':':
			RTS_ERR("required argument : -%c\n", optopt);
			goto exit;
		case '?':
			RTS_ERR("invalid param: -%c\n", optopt);
			goto exit;
		}
		value = (int)strtol(optarg, NULL, 0);
	}

	if (rts_enc_type < 0) {
		RTS_INFO("please assign encode type(-e h264/h265)\n");
		return RTS_OK;
	}

	ctrlopt.id = id;
	ctrlopt.value = value;

	test_stream(ctrlopt);
exit:
	rts_av_release();
	return 0;
}
