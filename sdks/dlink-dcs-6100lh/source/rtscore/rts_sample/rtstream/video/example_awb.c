/*
 * Realtek Semiconductor Corp.
 *
 * example/example_awb.c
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
	fprintf(stdout, "\t0--get_isp_awb\n");
	fprintf(stdout, "\t2--awb_auto\n");
	fprintf(stdout, "\t3--awb_temperature\n");
	fprintf(stdout, "\t4--awb_component\n");
	fprintf(stdout, "\t5--awb_ct_gain\n");
	fprintf(stdout, "\t6--refresh_isp_awb_statis\n");
	fprintf(stdout, "\t255--exit awb\n");
}

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\ta example to change awb parameter\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_awb [option]...\n");
	fprintf(stdout, "\n");
	fprintf(stdout, "-h, --help\thelp\n");
	fprintf(stdout, "-e, --enc\tencode type (h264 h265)\n");
	fprintf(stdout, "example:\n");
	fprintf(stdout, "\texample_awb -e h264\n");
	fprintf(stdout, "\n");
	print_command_info();
}


int test_awb_auto(struct rts_isp_awb_ctrl *awb)
{
	int r_gain;
	int b_gain;

	RTS_INFO("input r_gain,b_gain(%d, %d):",
		 awb->_auto.adjustment.r_gain,
		 awb->_auto.adjustment.b_gain);
	scanf("%d %d", &r_gain, &b_gain);

	awb->mode = RTS_ISP_AWB_AUTO;
	awb->_auto.adjustment.r_gain = r_gain;
	awb->_auto.adjustment.b_gain = b_gain;

	return rts_av_set_isp_awb(awb);
}

int test_awb_temperature(struct rts_isp_awb_ctrl *awb)
{
	int temperature;

	RTS_INFO("input temperature(%d):", awb->_manual.temperature);
	scanf("%d", &temperature);

	awb->mode = RTS_ISP_AWB_TEMPERATURE;
	awb->_manual.temperature = temperature;

	return rts_av_set_isp_awb(awb);
}

int test_awb_component(struct rts_isp_awb_ctrl *awb)
{
	int r;
	int g;
	int b;

	RTS_INFO("input component red,green,blue(%d,%d,%d):",
		 awb->_component.red,
		 awb->_component.green,
		 awb->_component.blue);
	scanf("%d %d %d", &r, &g, &b);

	awb->mode = RTS_ISP_AWB_COMPONENT;
	awb->_component.red = r;
	awb->_component.green = g;
	awb->_component.blue = b;

	return rts_av_set_isp_awb(awb);
}

int get_awb_ct_gain(void)
{
	struct rts_isp_awb_gain ct_gain;
	int ct;
	int ret;

	RTS_INFO("input ct:");
	scanf("%d", &ct);

	ret = rts_av_get_isp_awb_ct_gain(ct, &ct_gain);
	if (ret) {
		RTS_ERR("get awb ct gain fail, ret = %d\n", ret);
		return ret;
	}

	RTS_INFO("awb ct gain : r_gain = %d, b_gain = %d\n",
		 ct_gain.r_gain, ct_gain.b_gain);

	return RTS_OK;
}

void print_awb_ctrl(struct rts_isp_awb_ctrl *awb)
{
	char *mode_str;
	uint8_t *pdata;
	int i;

	switch (awb->mode) {
	case RTS_ISP_AWB_AUTO:
		mode_str = "auto";
		break;
	case RTS_ISP_AWB_TEMPERATURE:
		mode_str = "temperature";
		break;
	case RTS_ISP_AWB_COMPONENT:
		mode_str = "component";
		break;
	default:
		mode_str = "unknown";
		break;
	}

	RTS_INFO("--------\n");
	RTS_INFO("(%d x %d) %d\n",
		 awb->window_size.width, awb->window_size.height,
		 awb->window_num);
	RTS_INFO("mode : %s\n", mode_str);
	RTS_INFO("auto adjustment r gain:%d\n", awb->_auto.adjustment.r_gain);
	RTS_INFO("auto adjustment b gain:%d\n", awb->_auto.adjustment.b_gain);
	RTS_INFO("temperature:%d\n", awb->_manual.temperature);
	RTS_INFO("component r:%d\n", awb->_component.red);
	RTS_INFO("component g:%d\n", awb->_component.green);
	RTS_INFO("component b:%d\n", awb->_component.blue);
	RTS_INFO("r_means:\n");
	pdata = awb->statis.r_means;
	for (i = 0; i < awb->window_num; i++) {
		RTS_OPT("%3d", *pdata);
		if (i % 16 != 15 && i != awb->window_num - 1)
			RTS_OPT(" ");
		else
			RTS_OPT("\n");
		pdata++;
	}
	RTS_INFO("g_means:\n");
	pdata = awb->statis.g_means;
	for (i = 0; i < awb->window_num; i++) {
		RTS_OPT("%3d", *pdata);
		if (i % 16 != 15 && i != awb->window_num - 1)
			RTS_OPT(" ");
		else
			RTS_OPT("\n");
		pdata++;
	}
	RTS_INFO("b_means:\n");
	pdata = awb->statis.b_means;
	for (i = 0; i < awb->window_num; i++) {
		RTS_OPT("%3d", *pdata);
		if (i % 16 != 15 && i != awb->window_num - 1)
			RTS_OPT(" ");
		else
			RTS_OPT("\n");
		pdata++;
	}
}

static void ctrl_awb(void *arg)
{
	struct rts_isp_awb_ctrl *awb;
	int ret;

	ret = rts_av_query_isp_awb(&awb);
	if (ret) {
		RTS_ERR("query isp af ctrl fail, ret = %d\n", ret);
		rts_av_release();
		goto exit;
	}

	while (!g_exit) {
		int type;

		print_awb_ctrl(awb);
		print_command_info();
		RTS_INFO("please input command:\n");
		scanf("%d", &type);

		ret = RTS_OK;
		switch (type) {
		case 0:
			rts_av_get_isp_awb(awb);
			break;
		case 2:
			ret = test_awb_auto(awb);
			break;
		case 3:
			ret = test_awb_temperature(awb);
			break;
		case 4:
			ret = test_awb_component(awb);
			break;
		case 5:
			ret = get_awb_ct_gain();
			break;
		case 6:
			ret = rts_av_refresh_isp_awb_statis(awb);
			break;
		case 255:
			Termination(SIGINT);
			break;
		default:
			break;
		}
		usleep(1000);
	}

	RTS_SAFE_RELEASE(awb, rts_av_release_isp_awb);
exit:
	RTS_INFO("quit awb control thread\n");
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
	rts_pthreadpool_add_task(tpool, ctrl_awb, NULL, NULL);

	rts_av_start_recv(enc_chn);

	RTS_INFO("save to awb_out.%s\n", rts_enc_name);
	snprintf(outfile, sizeof(outfile), "awb_out.%s", rts_enc_name);
	pfile = fopen(outfile, "wb");
	if (!pfile)
		RTS_ERR("open encode file awb_out.%s fail\n", rts_enc_name);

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
