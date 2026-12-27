/*
 * Realtek Semiconductor Corp.
 *
 * example_change_resolution.c
 *
 * Copyright (C) 2017      Ming Qian<ming_qian@realsil.com.cn>
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <signal.h>
#include <rtscamkit.h>
#include <rtsavapi.h>
#include <rtsvideo.h>
#include <getopt.h>
#include <string.h>

enum {
	RTS_ENC_H264 = 0,
	RTS_ENC_H265,
};

static int rts_enc_type;
char rts_enc_name[10];

struct option longopts[] = {
	{"help", no_argument, NULL, 'h'},
	{"enc", required_argument, NULL, 'e'},
	{"out", required_argument, NULL, 'o'},
	{0, 0, 0, 0}
};

struct __dbg_strm {
	int isp;
	int enc;
	int jpg;
};

struct __dbg_setting {
	uint32_t width;
	uint32_t height;
	uint32_t fps;
};

struct __dbg_option {
	FILE *pfile;
	uint32_t number;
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
	fprintf(stdout, "\talter change resulution between 720p and 480p\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_change_resolution [OPTION]...\n");
	fprintf(stdout, "\n");
	fprintf(stdout, "-h, --help\thelp\n");
	fprintf(stdout, "-o, --out\toutput file\n");
	fprintf(stdout, "-e, --enc\tencode type (h264 h265)\n");
	fprintf(stdout, "example:\n");
	fprintf(stdout, "\texample_change_fps -e h264 -o file.h264\n");
	fprintf(stdout, "\n");
}

static void Snapshot(int sig)
{
	g_snapshot = 1;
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

static int destroy_strm(struct __dbg_strm *strm)
{
	RTS_ASSERT(strm);

	if (strm->isp >= 0) {
		rts_av_destroy_chn(strm->isp);
		strm->isp = -1;
	}
	if (strm->enc >= 0) {
		rts_av_destroy_chn(strm->enc);
		strm->enc = -1;
	}
	if (strm->jpg >= 0) {
		rts_av_destroy_chn(strm->jpg);
		strm->jpg = -1;
	}

	return 0;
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

static int create_strm(struct __dbg_strm *strm, int isp_id, int rotation,
		       struct __dbg_setting *setting)
{
	struct rts_isp_attr isp_attr;
	struct rts_jpgenc_attr jpg_attr;
	struct rts_av_profile profile;
	int ret;

	RTS_ASSERT(strm);
	RTS_ASSERT(setting);

	isp_attr.isp_id = isp_id;
	isp_attr.isp_buf_num = 2;
	strm->isp = rts_av_create_isp_chn(&isp_attr);
	if (strm->isp < 0) {
		RTS_ERR("fail to create isp chn, ret = %d\n", strm->isp);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}

	profile.fmt = RTS_V_FMT_YUV420SEMIPLANAR;
	profile.video.width = setting->width;
	profile.video.height = setting->height;
	profile.video.numerator = 1;
	profile.video.denominator = setting->fps;
	ret = rts_av_set_profile(strm->isp, &profile);
	if (ret) {
		RTS_ERR("set isp profile fail, ret = %d\n", ret);
		goto exit;
	}

	strm->enc = create_encode_chn();
	if (strm->enc < 0) {
		RTS_ERR("fail to create %s chn, ret = %d\n",
				rts_enc_name, strm->enc);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}

	jpg_attr.rotation = rotation;
	strm->jpg = rts_av_create_mjpeg_chn(&jpg_attr);
	if (strm->jpg < 0) {
		RTS_ERR("fail to create jpg chn, ret = %d\n", strm->jpg);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}

	ret = rts_av_bind(strm->isp, strm->enc);
	if (ret) {
		RTS_ERR("fail to bind isp and %s, ret %d\n",
				rts_enc_name, ret);
		goto exit;
	}

	ret = rts_av_bind(strm->isp, strm->jpg);
	if (ret) {
		RTS_ERR("fail to bind isp and mjpeg, ret %d\n", ret);
		goto exit;
	}

	return RTS_OK;
exit:
	destroy_strm(strm);
	return ret;
}

static int stop_strm(struct __dbg_strm *strm)
{
	RTS_ASSERT(strm);

	rts_av_stop_recv(strm->enc);

	rts_av_disable_chn(strm->isp);
	rts_av_disable_chn(strm->enc);
	rts_av_disable_chn(strm->jpg);

	return RTS_OK;
}

static int start_strm(struct __dbg_strm *strm)
{
	int ret;

	RTS_ASSERT(strm);

	ret = rts_av_enable_chn(strm->isp);
	if (ret) {
		RTS_ERR("enable isp %d fail, ret = %d\n", strm->isp, ret);
		goto error;
	}
	ret = rts_av_enable_chn(strm->enc);
	if (ret) {
		RTS_ERR("enable %s %d fail, ret = %d\n",
				rts_enc_name, strm->enc, ret);
		goto error;
	}
	ret = rts_av_enable_chn(strm->jpg);
	if (ret) {
		RTS_ERR("enable jpg %d fail, ret = %d\n", strm->jpg, ret);
		goto error;
	}

	ret = rts_av_start_recv(strm->enc);
	if (ret) {
		RTS_ERR("start recv %s fail, ret = %d\n",
				rts_enc_name, ret);
		goto error;
	}

	return RTS_OK;
error:
	stop_strm(strm);
	return ret;
}

static int change_resolution(struct __dbg_strm *strm,
			     struct __dbg_setting *setting)
{
	struct rts_av_profile profile;
	int ret;

	RTS_ASSERT(strm);
	RTS_ASSERT(setting);

	profile.fmt = RTS_V_FMT_YUV420SEMIPLANAR;
	profile.video.width = setting->width;
	profile.video.height = setting->height;
	profile.video.numerator = 1;
	profile.video.denominator = setting->fps;
	ret = rts_av_set_profile(strm->isp, &profile);
	if (ret)
		RTS_ERR("set isp profile fail, ret = %d\n", ret);

	return ret;
}

static int test_stream(struct __dbg_strm *strm, struct __dbg_option *option)
{
	uint32_t number = 0;
	struct rts_av_buffer *buffer = NULL;
	struct rts_av_callback cb;
	int ret;

	RTS_ASSERT(strm);
	RTS_ASSERT(option);

	while (!g_exit && number < option->number) {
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

			ret = rts_av_set_callback(strm->jpg, &cb, 0);
			if (ret)
				RTS_ERR("set mjpeg callback fail, ret = %d\n",
					ret);
		}

		if (rts_av_poll(strm->enc))
			continue;
		if (rts_av_recv(strm->enc, &buffer))
			continue;
		if (!buffer)
			continue;

		number++;
		if (option->pfile)
			fwrite(buffer->vm_addr, 1, buffer->bytesused,
			       option->pfile);
		rts_av_put_buffer(buffer);
		buffer = NULL;
	}

	rts_av_set_callback(strm->jpg, NULL, 0);

	RTS_INFO("get %d frames\n", number);

	return RTS_OK;
}

int main(int argc, char *argv[])
{
	int isp_id = 0;
	int rotation = RTS_AV_ROTATION_0;
	struct __dbg_strm strm;
	struct __dbg_setting setting;
	struct __dbg_option option;
	int ret;
	int c;
	char filename[100];
	int save = 0;

	rts_set_log_mask(RTS_LOG_MASK_CONS);

	if (argc < 2) {
		printf("need more parameters\n");
		printf("use -h to get help info\n");
		return -1;
	}

	while ((c = getopt_long(argc, argv,
				":he:o:", longopts, NULL)) != -1) {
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
		case 'o':
			snprintf(filename, sizeof(filename),
				"%s", optarg);
			save = 1;
			break;
		case '?':
			printf("invalid param: -%c\n", optopt);
			return RTS_RETURN(RTS_E_INVALID_ARG);
		default:
			break;
		}
	}

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);
	signal(SIGALRM, Snapshot);

	ret = rts_av_init();
	if (ret)
		return ret;

	strm.isp = -1;
	strm.enc = -1;
	strm.jpg = -1;

	setting.width = 1280;
	setting.height = 720;
	setting.fps = 15;

	option.pfile = NULL;
	option.number = 100;

	if (save)
		option.pfile = fopen(filename, "wb");
	else
		option.pfile = fopen("change_res.out", "wb");

	ret = create_strm(&strm, isp_id, rotation, &setting);
	if (ret)
		goto exit;

	RTS_INFO("send SIGIO(%d) to snapshot\n", SIGALRM);

	RTS_INFO("isp : %d, %s : %d, jpg : %d\n",
		 strm.isp, rts_enc_name, strm.enc, strm.jpg);

	while (!g_exit) {
		ret = start_strm(&strm);
		if (ret) {
			RTS_ERR("start fail, ret = %d\n", ret);
			break;
		}

		test_stream(&strm, &option);

		ret = stop_strm(&strm);
		if (ret) {
			RTS_ERR("stop fail, ret = %d\n", ret);
			break;
		}

		if (setting.width < 1280) {
			setting.width = 1280;
			setting.height = 720;
		} else {
			setting.width = 640;
			setting.height = 480;
		}
		ret = change_resolution(&strm, &setting);
		if (ret) {
			RTS_ERR("change resolution fail, ret = %d\n", ret);
			break;
		}
	}

	destroy_strm(&strm);

exit:
	RTS_SAFE_RELEASE(option.pfile, fclose);
	rts_av_release();

	return ret;
}
