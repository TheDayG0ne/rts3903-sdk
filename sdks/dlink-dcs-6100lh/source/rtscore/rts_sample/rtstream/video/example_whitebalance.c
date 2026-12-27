/*!
 * Realtek Semiconductor Corp.
 *
 * test/ctrl_isp/test_ctrl_isp.c
 *
 * Copyright (C) 2016      Ming Qian<ming_qian@realsil.com.cn>
 */
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <rtscamkit.h>
#include <rtsavapi.h>
#include <rtsvideo.h>
#include <getopt.h>
#include <rts_pthreadpool.h>

enum {
	RTS_ENC_H264 = 0,
	RTS_ENC_H265,
};

static int rts_enc_type;
char rts_enc_name[10];

struct option longopts[] = {
	{"help", no_argument, NULL, 'h'},
	{"enc", required_argument, NULL, 'e'},
	{"val", required_argument, NULL, 'v'},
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
	fprintf(stdout, "\ta example to change whitebalance\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_whitebalance [OPTION]...\n");
	fprintf(stdout, "\n");
	fprintf(stdout, "-h, --help\thelp\n");
	fprintf(stdout, "-v, --val\tvalue\n");
	fprintf(stdout, "-e, --enc\tencode type (h264 h265)\n");
	fprintf(stdout, "example:\n");
	fprintf(stdout, "\texample_whitebalance -e h264 -v 4500\n");
	fprintf(stdout, "\n");
}


static int test_get_whitebalance(void)
{
	struct rts_video_control ctrl;
	int ret;

	ret = rts_av_get_isp_ctrl(RTS_VIDEO_CTRL_ID_AWB_CTRL, &ctrl);
	if (ret) {
		RTS_ERR("get auto white balance fail, ret = %d\n", ret);
		return ret;
	}
	RTS_INFO("%s min = %d, max = %d, step = %d, default = %d, cur = %d\n",
		 ctrl.name, ctrl.minimum, ctrl.maximum,
		 ctrl.step, ctrl.default_value, ctrl.current_value);

	/* white balance is not in auto mode */
	if (!ctrl.current_value) {
		ret = rts_av_get_isp_ctrl(
				      RTS_VIDEO_CTRL_ID_WB_TEMPERATURE, &ctrl);
		if (ret) {
			RTS_ERR("get auto white balance fail, ret = %d\n", ret);
			return ret;
		}
		RTS_INFO("%s min = %d, max = %d, step = %d, default = %d, cur = %d\n",
			 ctrl.name, ctrl.minimum, ctrl.maximum,
			 ctrl.step, ctrl.default_value,
			 ctrl.current_value);
	}

	return RTS_OK;
}

static int test_set_whitebalance(int value)
{
	struct rts_video_control ctrl;
	int ret;

	ret = rts_av_get_isp_ctrl(
			      RTS_VIDEO_CTRL_ID_AWB_CTRL, &ctrl);
	if (ret) {
		RTS_ERR("get auto white balance fail, ret = %d\n", ret);
		return ret;
	}
	RTS_INFO("%s min = %d, max = %d, step = %d, default = %d, cur = %d\n",
		 ctrl.name, ctrl.minimum, ctrl.maximum,
		 ctrl.step, ctrl.default_value, ctrl.current_value);

	if (value == 0) {
		/* want to set it to auto, but now is manual */
		if (ctrl.current_value == 0) {
			ctrl.current_value = 1;
			ret = rts_av_set_isp_ctrl(RTS_VIDEO_CTRL_ID_AWB_CTRL,
						  &ctrl);
			if (ret) {
				RTS_ERR("set whitebalance fail, ret = %d\n",
					ret);
				return ret;
			}
		}
	} else {
		/* want to set it to manual, but now is auto */
		if (ctrl.current_value) {
			ctrl.current_value = 0;
			ret = rts_av_set_isp_ctrl(RTS_VIDEO_CTRL_ID_AWB_CTRL,
						  &ctrl);
			if (ret) {
				RTS_ERR("set whitebalance fail, ret = %d\n",
					ret);
				return ret;
			}
		}

		ret = rts_av_get_isp_ctrl(
				      RTS_VIDEO_CTRL_ID_WB_TEMPERATURE, &ctrl);
		if (ret) {
			RTS_ERR("get whitebalance fail, ret = %d\n", ret);
			return ret;
		}
		RTS_INFO("%s min = %d, max = %d, step = %d, default = %d, cur = %d\n",
			 ctrl.name, ctrl.minimum, ctrl.maximum,
			 ctrl.step, ctrl.default_value,
			 ctrl.current_value);

		if (value <= ctrl.maximum && value >= ctrl.minimum)
			ctrl.current_value = value;
		else
			ctrl.current_value = ctrl.default_value;
		ret = rts_av_set_isp_ctrl(
				      RTS_VIDEO_CTRL_ID_WB_TEMPERATURE, &ctrl);
		if (ret) {
			RTS_ERR("set whitebalance fail, ret = %d\n", ret);
			return ret;
		}

		/* get check whether the new value is set or not, */
		/* no need in actual use */
		ret = rts_av_get_isp_ctrl(
				      RTS_VIDEO_CTRL_ID_WB_TEMPERATURE, &ctrl);
		if (ret) {
			RTS_ERR("get whitebalance fail, ret = %d\n", ret);
			return ret;
		}
		RTS_INFO("%s min = %d, max = %d, step = %d, default = %d, cur = %d\n",
			 ctrl.name, ctrl.minimum, ctrl.maximum,
			 ctrl.step, ctrl.default_value,
			 ctrl.current_value);
	}

	return RTS_OK;
}

static void test_whitebalance(void *arg)
{
	int value;

	value = *((int *)arg);

	test_get_whitebalance();

	test_set_whitebalance(value);

	while (!g_exit)
		usleep(1000);

	RTS_INFO("quit test whitebalance thread\n");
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

int test_stream(int value)
{
	struct rts_isp_attr isp_attr;
	struct rts_av_profile profile;
	PthreadPool tpool = NULL;

	FILE *pfile = NULL;
	uint32_t number = 0;
	int isp = -1;
	int enc = -1;
	int ret;
	char outfile[100];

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

	enc = create_encode_chn();
	if (enc < 0) {
		RTS_ERR("fail to create %s chn, ret = %d\n",
				rts_enc_name, enc);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}
	RTS_INFO("%s chn : %d\n", rts_enc_name, enc);

	ret = rts_av_bind(isp, enc);
	if (ret) {
		RTS_ERR("fail to bind isp and encode, ret %d\n", ret);
		goto exit;
	}

	rts_av_enable_chn(isp);
	rts_av_enable_chn(enc);

	tpool = rts_pthreadpool_init(1);
	if (!tpool) {
		ret = -1;
		goto exit;
	}
	rts_pthreadpool_add_task(tpool, test_whitebalance, &value, NULL);

	rts_av_start_recv(enc);

	RTS_INFO("save to whitebalance_out.%s\n", rts_enc_name);
	snprintf(outfile, sizeof(outfile), "whitebalance_out.%s",
			rts_enc_name);
	pfile = fopen(outfile, "wb");
	if (!pfile)
		RTS_ERR("open encode file whitebalance_out.%s fail\n",
				rts_enc_name);

	while (!g_exit) {
		struct rts_av_buffer *buffer = NULL;

		usleep(1000);

		if (rts_av_poll(enc))
			continue;
		if (rts_av_recv(enc, &buffer))
			continue;

		if (buffer) {
			fwrite(buffer->vm_addr, 1,
			       buffer->bytesused, pfile);
			number++;
			rts_av_put_buffer(buffer);
		}
	}

	rts_av_disable_chn(isp);
	rts_av_disable_chn(enc);

	RTS_SAFE_RELEASE(pfile, fclose);

	RTS_INFO("\n");
	RTS_INFO("get %d frames\n", number);
exit:

	RTS_SAFE_RELEASE(tpool, rts_pthreadpool_destroy);
	if (isp >= 0) {
		rts_av_destroy_chn(isp);
		isp = -1;
	}
	if (enc >= 0) {
		rts_av_destroy_chn(enc);
		enc = -1;
	}

	return ret;
}

int main(int argc, char *argv[])
{
	int ret = 0;
	int c;
	int value = 4500;

	if (argc < 2) {
		printf("need more parameters\n");
		printf("use -h to get help info\n");
		return -1;
	}
	while ((c = getopt_long(argc, argv,
				":he:v:", longopts, NULL)) != -1) {
		switch (c) {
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
		case 'v':
			value = strtol(optarg, NULL, 0);
			break;
		case '?':
			printf("invalid param: -%c\n", optopt);
			return RTS_RETURN(RTS_E_INVALID_ARG);
		default:
			break;
		}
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

	test_stream(value);

	rts_av_release();
	return 0;
}
