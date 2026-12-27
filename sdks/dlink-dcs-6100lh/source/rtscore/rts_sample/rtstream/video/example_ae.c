/*
 * Realtek Semiconductor Corp.
 *
 * example/example_ae.c
 *
 * Copyright (C) 2016      Ming Qian<ming_qian@realsil.com.cn>
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <pthread.h>
#include <sys/time.h>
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
	{0, 0, 0, 0}
};

static int g_exit;

static void Termination(int sign)
{
	g_exit = 1;
}

void print_command_info(void)
{
	fprintf(stdout, "please input the command\n");
	fprintf(stdout, "\t2--set_ae_auto\n");
	fprintf(stdout, "\t3--test_total_ae_gain\n");
	fprintf(stdout, "\t4--test_ae_gain\n");
	fprintf(stdout, "\t5--test_ae_exposure_time\n");
	fprintf(stdout, "\t6--test_ae_target_delta\n");
	fprintf(stdout, "\t7--test_ae_gain_max\n");
	fprintf(stdout, "\t8--test_ae_min_fps\n");
	fprintf(stdout, "\t9--test_ae_weight\n");
	fprintf(stdout, "\t255 and 0--exit ae\n");
}

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\texample to auto exposure\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_ae [option]...\n");
	fprintf(stdout, "\n");
	fprintf(stdout, "-h, --help\thelp\n");
	fprintf(stdout, "-e, --enc\tencode type (h264 h265)\n");
	fprintf(stdout, "example:\n");
	fprintf(stdout, "\texample_ae -e h264\n");
	fprintf(stdout, "\n");
	print_command_info();
}

int set_ae_auto(struct rts_isp_ae_ctrl *ae)
{
	ae->mode = RTS_ISP_AE_AUTO;

	return rts_av_set_isp_ae(ae);
}

int test_total_ae_gain(struct rts_isp_ae_ctrl *ae)
{
	int total_gain;

	RTS_INFO("input total gain(%d):", ae->_manual.total_gain);
	scanf("%d", &total_gain);

	ae->mode = RTS_ISP_AE_MANUAL;
	ae->_manual.total_gain = total_gain;

	return rts_av_set_isp_ae(ae);
}

int test_ae_gain(struct rts_isp_ae_ctrl *ae)
{
	int analog;
	int digital;
	int isp_digital;

	RTS_INFO("input analog digital isp_digital(%d,%d,%d):",
		 ae->_manual.gain.analog,
		 ae->_manual.gain.digital,
		 ae->_manual.gain.isp_digital);
	scanf("%d %d %d", &analog, &digital, &isp_digital);

	ae->mode = RTS_ISP_AE_MANUAL;
	ae->_manual.gain.analog = analog;
	ae->_manual.gain.digital = digital;
	ae->_manual.gain.isp_digital = isp_digital;

	return rts_av_set_isp_ae(ae);
}

int test_ae_exposure_time(struct rts_isp_ae_ctrl *ae)
{
	int exposure_time;

	RTS_INFO("input exposure_time(%d):", ae->_manual.exposure_time);
	scanf("%d", &exposure_time);

	ae->mode = RTS_ISP_AE_MANUAL;
	ae->_manual.exposure_time = exposure_time;

	return rts_av_set_isp_ae(ae);
}

int test_ae_target_delta(struct rts_isp_ae_ctrl *ae)
{
	int target_delta;

	RTS_INFO("input target_delta(%d):", ae->_auto.target_delta);
	scanf("%d", &target_delta);

	ae->mode = RTS_ISP_AE_AUTO;
	ae->_auto.target_delta = target_delta;

	return rts_av_set_isp_ae(ae);
}

int test_ae_gain_max(struct rts_isp_ae_ctrl *ae)
{
	int gain_max;

	RTS_INFO("input gain_max(%d):", ae->_auto.gain_max);
	scanf("%d", &gain_max);

	ae->mode = RTS_ISP_AE_AUTO;
	ae->_auto.gain_max = gain_max;

	return rts_av_set_isp_ae(ae);
}

int test_ae_min_fps(struct rts_isp_ae_ctrl *ae)
{
	int min_fps;

	RTS_INFO("input min_fps(%d):", ae->_auto.min_fps);
	scanf("%d", &min_fps);

	ae->mode = RTS_ISP_AE_AUTO;
	ae->_auto.min_fps = min_fps;

	return rts_av_set_isp_ae(ae);
}

int test_ae_weight(struct rts_isp_ae_ctrl *ae)
{
	ae->mode = RTS_ISP_AE_AUTO;
	ae->_auto.win_weights[0] = 2;

	return rts_av_set_isp_ae(ae);
}

void print_ae_ctrl(struct rts_isp_ae_ctrl *ae)
{
	int i;

	RTS_INFO("--------\n");
	RTS_INFO("(%d x %d) %d %d\n",
		 ae->window_size.width, ae->window_size.height,
		 ae->window_num, ae->histogram_num);
	RTS_INFO("mode : %s\n",
		 ae->mode == RTS_ISP_AE_AUTO ? "auto" : "manual");
	RTS_INFO("total_gain : %d\n", ae->_manual.total_gain);
	RTS_INFO("gain analog : %d\n", ae->_manual.gain.analog);
	RTS_INFO("gain digital : %d\n", ae->_manual.gain.digital);
	RTS_INFO("gain isp_digital : %d\n", ae->_manual.gain.isp_digital);
	RTS_INFO("exposure_time : %d\n", ae->_manual.exposure_time);
	RTS_INFO("weights :\n");
	for (i = 0; i < ae->window_num; i++) {
		uint8_t *pdata = ae->_auto.win_weights + i;

		RTS_OPT("%3d", *pdata);
		if (i % 16 != 15 && i != ae->window_num - 1)
			RTS_OPT(" ");
		else
			RTS_OPT("\n");
	}
	RTS_INFO("target_delta : %d\n", ae->_auto.target_delta);
	RTS_INFO("gain_max : %d\n", ae->_auto.gain_max);
	RTS_INFO("min_fps : %d\n", ae->_auto.min_fps);
	RTS_INFO("statis:\n");
	RTS_INFO("y_mean : %d\n", ae->statis.y_mean);
	RTS_INFO("window y_means:\n");
	for (i = 0; i < ae->window_num; i++) {
		uint8_t *pdata = ae->statis.win_y_means + i;

		RTS_OPT("%3d", *pdata);
		if (i % 16 != 15 && i != ae->window_num - 1)
			RTS_OPT(" ");
		else
			RTS_OPT("\n");
	}
	RTS_INFO("histogram:\n");
	for (i = 0; i < ae->histogram_num; i++) {
		uint16_t *pdata = ae->statis.histogram_info + i;

		RTS_OPT("%5d", *pdata);
		if (i % 16 != 15 && i != ae->histogram_num - 1)
			RTS_OPT(" ");
		else
			RTS_OPT("\n");
	}
}

static void ctrl_ae(void *arg)
{
	struct rts_isp_ae_ctrl *ae;
	int ret;

	ret = rts_av_query_isp_ae(&ae);
	if (ret) {
		RTS_ERR("query isp ae ctrl fail, ret = %d\n", ret);
		rts_av_release();
		goto exit;
	}

	while (!g_exit) {
		int type;

		usleep(1000);
		rts_av_get_isp_ae(ae);
		print_ae_ctrl(ae);
		print_command_info();
		scanf("%d", &type);
		RTS_INFO("type = %d\n", type);

		ret = RTS_OK;

		switch (type) {
		case 0:
			Termination(SIGINT);
			break;
		case 2:
			ret = set_ae_auto(ae);
			break;
		case 3:
			ret = test_total_ae_gain(ae);
			break;
		case 4:
			ret = test_ae_gain(ae);
			break;
		case 5:
			ret = test_ae_exposure_time(ae);
			break;
		case 6:
			ret = test_ae_target_delta(ae);
			break;
		case 7:
			ret = test_ae_gain_max(ae);
			break;
		case 8:
			ret = test_ae_min_fps(ae);
			break;
		case 9:
			ret = test_ae_weight(ae);
			break;
		case 255:
			Termination(SIGINT);
			break;
		default:
			break;
		}

		if (ret)
			break;
	}

	RTS_SAFE_RELEASE(ae, rts_av_release_isp_ae);
exit:
	RTS_INFO("quit ae control thread\n");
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

int test_stream(void)
{
	struct rts_isp_attr isp_attr;
	struct rts_av_profile profile;
	PthreadPool tpool = NULL;

	FILE *pfile = NULL;
	uint32_t number = 0;
	int isp = -1;
	int enc_chn = -1;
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
		RTS_ERR("fail to bind isp and encode, ret %d\n", ret);
		goto exit;
	}

	rts_av_enable_chn(isp);
	rts_av_enable_chn(enc_chn);

	tpool = rts_pthreadpool_init(1);
	if (!tpool) {
		ret = -1;
		goto exit;
	}
	rts_pthreadpool_add_task(tpool, ctrl_ae, NULL, NULL);

	rts_av_start_recv(enc_chn);

	RTS_INFO("save to ae_out.%s\n", rts_enc_name);
	snprintf(outfile, sizeof(outfile), "ae_out.%s", rts_enc_name);
	pfile = fopen(outfile, "wb");
	if (!pfile)
		RTS_ERR("open encode file ae_out.%s fail\n", rts_enc_name);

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
	int ret;

	if (argc < 2) {
		printf("need more parameters\n");
		printf("use -h to get help info\n");
		return -1;
	}

	while ((c = getopt_long(argc, argv,
				":he:", longopts, NULL)) != -1) {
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
		case '?':
			printf("invalid param: -%c\n", optopt);
			return RTS_RETURN(RTS_E_INVALID_ARG);
		default:
			break;
		}
	}

	rts_set_log_mask(RTS_LOG_MASK_CONS);

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	ret = rts_av_init();
	if (ret) {
		RTS_ERR("rts_av_init fail\n");
		return ret;
	}

	test_stream();

	rts_av_release();

	return 0;
}
