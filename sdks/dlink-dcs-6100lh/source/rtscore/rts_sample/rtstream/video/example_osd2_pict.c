/*!
 * Realtek Semiconductor Corp.
 *
 * example/example_osd2_pict.c
 *
 * Copyright (C) 2017      Wil Shi<wil_shi@realsil.com.cn>
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <sys/time.h>
#include <rtsavapi.h>
#include <rtsvideo.h>
#include <rtscolor.h>
#include <rtscamkit.h>
#include <getopt.h>

struct option longopts[] = {
	{"help", no_argument, NULL, 'h'},
	{"pict", no_argument, NULL, 'p'},
	{"encode", no_argument, NULL, 'e'},
	{"change", no_argument, NULL, 'c'},
	{0, 0, 0, 0}
};

struct strm {
	int isp;
	int enc;
	int osd;
};

struct osd2_info {
	struct strm stream;
	char filename[128];

	struct rts_video_osd2_attr *attr;
	enum rts_osd2_blk_fmt mode;
	uint32_t end_x;
	uint32_t end_y;

	uint8_t *buf;
	uint32_t len;
};

enum {
	RTS_ENC_H264 = 0,
	RTS_ENC_H265,
};

static int g_exit;

static int rts_enc_type = -1;
char rts_enc_name[10];

enum rts_osd2_blk_fmt __get_mode_val(int mode)
{
	switch (mode) {
	case 0:
				return RTS_OSD2_BLK_FMT_1BPP;
	case 1:
		return RTS_OSD2_BLK_FMT_RGBA1111;
	case 2:
		return RTS_OSD2_BLK_FMT_RGBA2222;
	case 3:
		return RTS_OSD2_BLK_FMT_RGBA4444;
	case 4:
		return RTS_OSD2_BLK_FMT_RGBA5551;
	case 5:
		return RTS_OSD2_BLK_FMT_RGBA8888;
	default:
		return -1;
	}
}

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\tan example to for example_osd2_pict\n");
	fprintf(stdout, "\tyou need to kill peacock before you test it.\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_osd2_pict"
			" -p [picname width height mode] -e [h264/h265]\n");
	fprintf(stdout, "\t[mode] can take a value of 0~5:\n");
	fprintf(stdout, "\t\t0: RTS_OSD2_BLK_FMT_1BPP\n");
	fprintf(stdout, "\t\t1: RTS_OSD2_BLK_FMT_RGBA1111\n");
	fprintf(stdout, "\t\t2: RTS_OSD2_BLK_FMT_RGBA2222\n");
	fprintf(stdout, "\t\t3: RTS_OSD2_BLK_FMT_RGBA4444\n");
	fprintf(stdout, "\t\t4: RTS_OSD2_BLK_FMT_RGBA5551\n");
	fprintf(stdout, "\t\t5: RTS_OSD2_BLK_FMT_RGBA8888\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_osd2_pict "
			"-p 1bpp.pict 640 480 0 -e (h264/h265)\n");
}

int __set_osd_attr(struct osd2_info *osd2)
{
	int mode;
	struct rts_video_osd2_attr *attr;

	if (!osd2)
		return RTS_RETURN(RTS_E_NULL_POINT);

	attr = osd2->attr;

	mode = __get_mode_val(osd2->mode);
	if (mode < 0) {
		RTS_ERR("block color mode is invalid\n");
		return mode;
	}

	attr->blocks->picture.length = osd2->len;
	attr->blocks->picture.pdata = osd2->buf;
	attr->blocks->picture.pixel_fmt = mode;

	attr->blocks->rect.left = 0;
	attr->blocks->rect.top = 0;
	attr->blocks->rect.right = osd2->end_x;
	attr->blocks->rect.bottom = osd2->end_y;

	attr->blocks->enable = RTS_TRUE;

	return rts_av_set_osd2_single(attr, 0);
}

int change_osd(struct osd2_info *osd2)
{
	if (!osd2)
		return RTS_RETURN(RTS_E_NULL_POINT);

	memset(osd2->buf, 0xff, osd2->len);

	return __set_osd_attr(osd2);
}

int enable_osd(struct osd2_info *osd2)
{
	FILE *fp = NULL;
	int ret = -1;

	if (!osd2)
		return RTS_RETURN(RTS_E_NULL_POINT);

	fp = fopen(osd2->filename, "rb");
	if (!fp) {
		RTS_ERR("open failed\n");
		return RTS_RETURN(RTS_E_OPEN_FAIL);
	}

	if (fread(osd2->buf, sizeof(char), osd2->len, fp) != osd2->len) {
		RTS_ERR("read failed\n");
		goto exit;
	}

	ret = __set_osd_attr(osd2);
exit:
	RTS_SAFE_RELEASE(fp, fclose);
	return ret;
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

static int create_strm(struct strm *stream)
{
	struct rts_isp_attr isp_attr;
	struct rts_av_profile profile;
	int ret;

	isp_attr.isp_id = 0;
	isp_attr.isp_buf_num = 2;
	stream->isp = rts_av_create_isp_chn(&isp_attr);
	if (stream->isp < 0) {
		RTS_ERR("fail to create isp chn, ret = %d\n", stream->isp);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}

	stream->osd = rts_av_create_osd_chn();
	if (stream->osd < 0) {
		RTS_ERR("fail to create osd chn, ret = %d\n", stream->osd);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}

	stream->enc = create_encode_chn();
	if (stream->enc < 0) {
		RTS_ERR("fail to create %s chn, ret = %d\n",
				rts_enc_name, stream->enc);
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}

	profile.fmt = RTS_V_FMT_YUV420SEMIPLANAR;
	profile.video.width = 1280;
	profile.video.height = 720;
	profile.video.numerator = 1;
	profile.video.denominator = 15;
	ret = rts_av_set_profile(stream->isp, &profile);
	if (ret) {
		RTS_ERR("set isp profile fail, ret = %d\n", ret);
		goto exit;
	}
	rts_av_bind(stream->isp, stream->osd);
	rts_av_bind(stream->osd, stream->enc);

	return RTS_OK;
exit:
	if (stream->isp >= 0) {
		rts_av_destroy_chn(stream->isp);
		stream->isp = -1;
	}
	if (stream->enc >= 0) {
		rts_av_destroy_chn(stream->enc);
		stream->enc = -1;
	}
	if (stream->osd >= 0) {
		rts_av_destroy_chn(stream->osd);
		stream->osd = -1;
	}

	return ret;

}

static void Termination(int sign)
{
	g_exit = 1;
}

int main(int argc, char *argv[])
{
	struct rts_av_buffer *buffer = NULL;

	struct strm stream;
	int ret = RTS_OK;
	int c;
	int number = 0;
	FILE *pfile = NULL;
	uint32_t width = 1280;
	uint32_t height = 720;
	struct timeval begin, end;
	unsigned long delta;
	struct osd2_info osd2;
	int flag_change = RTS_FALSE;
	char outfile[128];

	rts_set_log_mask(RTS_LOG_MASK_CONS);

	if (argc < 2 || (argc < 8 && strcmp(argv[1], "-h") != 0)) {
		RTS_ERR("need more parameters\n");
		RTS_ERR("use -h to get help info\n");
		return -1;
	}

	memset(&osd2, 0, sizeof(osd2));
	while ((c = getopt_long(argc, argv,
			":hp:e:c", longopts, NULL)) != -1) {
		switch (c) {
		case 'h':
			print_help_info();
			return RTS_OK;
		case 'p':
			if (argc < optind + 3) {
				RTS_ERR("need more parameters\n");
				RTS_ERR("use -h to get help info\n");
				return -1;
			}
			strcpy(osd2.filename, optarg);
			osd2.end_x = (uint32_t)strtol(argv[optind++], NULL, 0);
			osd2.end_y = (uint32_t)strtol(argv[optind++], NULL, 0);
			osd2.mode = (int)strtol(argv[optind], NULL, 0);
			break;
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
		case 'c':
			flag_change = RTS_TRUE;
			break;
		case ':':
			RTS_ERR("required argument : -%c\n", optopt);
			break;
		case '?':
			RTS_ERR("invalid param: -%c\n", optopt);
			break;
		}
	}

	if (rts_enc_type < 0) {
		RTS_INFO("please assign encode type(-e h264/h265)\n");
		return RTS_OK;
	}

	if (!osd2.filename || !osd2.end_x || !osd2.end_y) {
		RTS_INFO("please assign pict file\n");
		return RTS_OK;
	}

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	ret = rts_av_init();
	if (ret) {
		RTS_ERR("rts_av_init fail\n");
		return ret;
	}

	ret = create_strm(&stream);
	if (ret < 0) {
		RTS_ERR("create stream fail, ret = %d\n", ret);
		goto exit;
	}
	osd2.stream = stream;

	osd2.len = rts_get_file_size(osd2.filename);
	if (!osd2.len) {
		RTS_ERR("get file size fail, at %s\n", __func__);
		ret = RTS_RETURN(RTS_E_GET_FAIL);
		goto exit;
	}

	osd2.buf = (uint8_t *)rts_malloc(osd2.len);
	if (!osd2.buf) {
		RTS_ERR("malloc block pdata fail, at %s\n", __func__);
		ret = RTS_RETURN(RTS_E_NULL_POINT);
		goto exit;
	}

	ret = rts_av_query_osd2(osd2.stream.osd, &osd2.attr);
	if (ret < 0) {
		RTS_ERR("%s, query osd2 attr fail\n", __func__);
		goto exit;
	}

	ret = enable_osd(&osd2);
	if (ret < 0) {
		RTS_ERR("%s, enable osd fail, ret = %d\n", __func__, ret);
		goto exit;
	}

	rts_av_enable_chn(osd2.stream.isp);
	rts_av_enable_chn(osd2.stream.enc);
	rts_av_enable_chn(osd2.stream.osd);

	rts_av_start_recv(osd2.stream.enc);

	sprintf(outfile, "out.%s", rts_enc_name);
	pfile = fopen(outfile, "wb");
	gettimeofday(&begin, NULL);

	while (!g_exit) {
		usleep(1000);
		gettimeofday(&end, NULL);
		delta = (end.tv_sec - begin.tv_sec) * 1000 +
			end.tv_usec / 1000 - begin.tv_usec / 1000;
		if (delta >= 10000)
			break;

		if (flag_change) {
			if ((number % 50) == 1)
				ret = change_osd(&osd2);

			if ((number % 50) == 25)
				ret = enable_osd(&osd2);

			if (ret < 0)
				RTS_ERR("change osd in preview fail\n");
		}

		if (rts_av_poll(osd2.stream.enc))
			continue;
		if (rts_av_recv(osd2.stream.enc, &buffer))
			continue;
		if (buffer) {
			number++;
			if (pfile)
				fwrite(buffer->vm_addr, 1,
				       buffer->bytesused, pfile);
			rts_av_put_buffer(buffer);
			buffer = NULL;
		}
	}

	rts_av_disable_chn(osd2.stream.isp);
	rts_av_disable_chn(osd2.stream.enc);
	rts_av_disable_chn(osd2.stream.osd);

	RTS_SAFE_RELEASE(pfile, fclose);

	RTS_INFO("get %d frames\n", number);
exit:
	RTS_SAFE_DELETE(osd2.buf);
	RTS_SAFE_RELEASE(osd2.attr, rts_av_release_osd2);

	if (osd2.stream.isp >= 0) {
		rts_av_destroy_chn(osd2.stream.isp);
		osd2.stream.isp = -1;
	}
	if (osd2.stream.enc >= 0) {
		rts_av_destroy_chn(osd2.stream.enc);
		osd2.stream.enc = -1;
	}
	if (osd2.stream.osd >= 0) {
		rts_av_destroy_chn(osd2.stream.osd);
		osd2.stream.osd = -1;
	}

	return ret;
}
