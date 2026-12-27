/*!
 * Realtek Semiconductor Corp.
 *
 * example/example_osd2_freetype.c
 *
 * Copyright (C) 2017      Wil Shi<wil_shi@realsil.com.cn>
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/time.h>
#include <time.h>
#include <pthread.h>
#include <math.h>
#include <signal.h>
#include <rtsavapi.h>
#include <rtsvideo.h>
#include <rtscolor.h>
#include <rtscamkit.h>
#include <rts_pthreadpool.h>
#include <getopt.h>

#include <freetype2/ft2build.h>
#include FT_FREETYPE_H


#define PIXEL_SIZE	64
#define ROTATE_SET	0
#define ALPHA		0
#define ORIGIN_OFFSET	10

#define ORIGIN_X	0
#define ORIGIN_Y	(PIXEL_SIZE - ORIGIN_OFFSET)
#define ORIGIN_X_ROTATE		(PIXEL_SIZE - ORIGIN_OFFSET)
#define ORIGIN_Y_ROTATE		(PIXEL_SIZE / 2)

#define HEIGHT	PIXEL_SIZE
#define WIDTH	(PIXEL_SIZE / 2)
#define WIDTH_CH	PIXEL_SIZE

#define COLOR_2222	0x3f

enum {
	RTS_ENC_H264 = 0,
	RTS_ENC_H265,
};

struct strm {
	int isp;
	int enc;
	int osd;
};

struct osd2_info {
	struct strm stream;
	char filename[128];
	FT_Library library;
	FT_Face face;
	struct rts_video_osd2_attr *attr;
	int rotate;
};

struct text_info {
	char *text;
	int cnt;
	uint32_t x;
	uint32_t y;
	uint8_t *pdata;
	uint32_t len;
};

static int g_exit;

static int rts_enc_type = -1;
char rts_enc_name[10];

uint8_t *image_pattern;
uint8_t image_2222[20 * WIDTH * HEIGHT];
uint8_t image_8888[20 * WIDTH * HEIGHT * 4];


struct option longopts[] = {
	{"help", no_argument, NULL, 'h'},
	{"enc", no_argument, NULL, 'e'},
	{"file", no_argument, NULL, 'f'},
	{0, 0, 0, 0}
};

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\tan example for example_osd2_freetype\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_example_osd2_freetype"
			" -f [font file] -e [h264/h265]\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_osd2_freetype -f example.ttc -e h265\n");
}

void __image_to_8888(uint8_t *src, uint8_t *dst, uint32_t len)
{
	int i;
	int j;

	for (i = 0; i < len; i++) {
		j = i * 4;
		dst[j] = (src[i] << 6) & 0xC0;
		dst[j + 1] = (src[i] << 4) & 0xC0;
		dst[j + 2] = (src[i] << 2) & 0xC0;
		if (ALPHA != 0)
			dst[j + 3] = ALPHA;
		else
			dst[j + 3] = (src[i] & 0xC0) ? (src[i] & 0xC0) : 0;
	}
}

void __draw_image_pattern(FT_Bitmap *bitmap, FT_Int x, FT_Int y,
			  uint8_t *buf, int flag_rotate, int flag_ch)
{
	FT_Int  i, j, p, q;
	FT_Int  x_max = x + bitmap->width;
	FT_Int  y_max = y + bitmap->rows;
	int width;
	int height;
	uint32_t len;

	if (flag_rotate) {
		width = HEIGHT;
		height = WIDTH;
	} else {
		width = WIDTH;
		height = HEIGHT;
	}

	if (flag_ch) {
		if (flag_rotate)
			height = WIDTH_CH;
		else
			width = WIDTH_CH;
	}

	for (i = x, p = 0; i < x_max; i++, p++) {
		for (j = y, q = 0; j < y_max; j++, q++) {
			if (i < 0 || j < 0 || i >= width || j >= height)
				continue;

			buf[j * width + i] |=
					bitmap->buffer[q * bitmap->width + p];
		}
	}

	len = width * height;
	for (i = 0; i < len; i++)
		buf[i] = buf[i] > 0 ? ((buf[i] & 0xC0) | COLOR_2222) : buf[i];
}

int __get_pict_from_pattern(struct osd2_info *osd2,
			    struct text_info *txt)
{
	int i;
	int val;
	char *text = txt->text;
	int len = strlen(text);

	for (i = 0; i < len; i++) {
		if (text[i] == ':')
			val = 10;
		else
			val = (int)(text[i] - '0');
		if (osd2->rotate) {
			memcpy((image_2222 + (len - i - 1) * HEIGHT * WIDTH),
			       (image_pattern + val * HEIGHT * WIDTH),
			       HEIGHT * WIDTH);
		} else {
			int p;
			int q;
			uint8_t *src =
					image_pattern + val * HEIGHT * WIDTH;

			for (p = 0; p < HEIGHT; p++) {
				for (q = 0; q < WIDTH; q++)
					image_2222[p * WIDTH * txt->cnt
						     + i * WIDTH + q]
						= src[p * WIDTH + q];
			}
		}
	}
	__image_to_8888(image_2222, image_8888, HEIGHT * WIDTH * txt->cnt);

	txt->pdata = image_8888;
	txt->len = HEIGHT * WIDTH * txt->cnt * 4;
	return RTS_OK;
}

void load_char(struct osd2_info *osd2, uint16_t c,
	       uint8_t *pdata)
{
	FT_GlyphSlot  slot;
	FT_Matrix     matrix;		      /* transformation matrix */
	FT_Vector     pen;
	FT_Error      error;

	double	      angle;
	int	      target_height;
	double	      angle_tmp;
	int	      origin_x;
	int	      origin_y;

	uint32_t width;
	int flag_ch = c > 127 ? 1 : 0;

	if (flag_ch)
		width = WIDTH_CH;
	else
		width = WIDTH;

	if (!pdata || !osd2)
		return;

	if (osd2->rotate) {
		angle_tmp = 90.0;
		target_height = width;
		origin_x = ORIGIN_X_ROTATE;
		if (flag_ch)
			origin_y = ORIGIN_Y_ROTATE * 2;
		else
			origin_y = ORIGIN_Y_ROTATE;
	} else {
		angle_tmp = 0.0;
		target_height = HEIGHT;
		origin_x = ORIGIN_X;
		origin_y = ORIGIN_Y;
	}

	FT_Face *pface = &osd2->face;

	angle = (angle_tmp / 360) * 3.14159 * 2;

	slot = (*pface)->glyph;

	/* set up matrix */
	matrix.xx = (FT_Fixed)(cos(angle) * 0x10000L);
	matrix.xy = (FT_Fixed)(-sin(angle) * 0x10000L);
	matrix.yx = (FT_Fixed)(sin(angle) * 0x10000L);
	matrix.yy = (FT_Fixed)(cos(angle) * 0x10000L);

	/* the pen position in 26.6 cartesian space coordinates; */
	/* start at (origin_x, origin_y) relative to the upper left corner  */
	pen.x = origin_x * 64;
	pen.y = (target_height - origin_y) * 64;

	/* set transformation */
	FT_Set_Transform(*pface, &matrix, &pen);

	/* load glyph image into the slot (erase previous one) */
	error = FT_Load_Char(*pface, c, FT_LOAD_RENDER);
	if (error)
		return;		  /* ignore errors */

	/* now, draw to our target surface (convert position) */
	__draw_image_pattern(&slot->bitmap, slot->bitmap_left,
			     target_height - slot->bitmap_top,
			     pdata, osd2->rotate, flag_ch);
}

int set_osd2_timedate(struct osd2_info *osd2,
		      struct text_info *text, int blkidx)
{
	int ret;
	struct rts_video_osd2_attr *attr = osd2->attr;
	struct rts_video_osd2_block *block;

	if (!attr)
		return RTS_RETURN(RTS_E_NULL_POINT);

	ret = __get_pict_from_pattern(osd2, text);
	if (ret < 0) {
		RTS_ERR("%s, get blk pict fail\n", __func__);
		return ret;
	}

	block = &attr->blocks[blkidx];

	block->picture.length = text->len;
	block->picture.pdata = text->pdata;
	block->picture.pixel_fmt = RTS_OSD2_BLK_FMT_RGBA8888;

	block->rect.left = text->x;
	block->rect.top = text->y;
	if (osd2->rotate) {
		block->rect.right = text->x + HEIGHT;
		block->rect.bottom = text->y + WIDTH * text->cnt;
	} else {
		block->rect.right = text->x + WIDTH * text->cnt;
		block->rect.bottom = text->y + HEIGHT;
	}
	block->enable = 1;

	ret = rts_av_set_osd2_single(attr, blkidx);
	if (ret < 0)
		RTS_ERR("set osd2 fail, ret = %d\n", ret);

	return ret;
}

int __adjust_txt_pict(struct osd2_info *osd2,
		      char *txt, uint8_t *dst, uint32_t len)
{
	int i;
	uint8_t *tmp;
	uint32_t width;
	int w = 0;

	if (!osd2 || !txt || !dst)
		return RTS_RETURN(RTS_E_NULL_POINT);

	tmp = (uint8_t *)rts_malloc(len);
	if (!tmp)
		return RTS_RETURN(RTS_E_NO_MEMORY);

	memcpy(tmp, dst, len);

	for (i = 0; i < strlen(txt); i++) {
		if (0x0e == ((uint8_t)txt[i]) >> 4) {
			width = WIDTH_CH;
			i += 2;
		} else {
			width = WIDTH;
		}

		if (osd2->rotate) {
			memcpy((dst + (len / HEIGHT - w - width) * HEIGHT),
			       (tmp + w * HEIGHT),
			       width * HEIGHT);
		} else {
			int p;
			int q;
			uint8_t *src = tmp + w * HEIGHT;

			for (p = 0; p < HEIGHT; p++) {
				for (q = 0; q < width; q++)
					dst[p * len / HEIGHT + w + q]
						= src[p * width + q];
			}
		}
		w += width;
	}

	rts_free(tmp);
	return RTS_OK;
}

int set_osd2_text(void *osd2_info)
{
	struct osd2_info *osd2 = osd2_info;
	struct rts_video_osd2_attr *attr = osd2->attr;
	struct rts_video_osd2_block *block;
	char show_txt[] = "苏州Realsil";
	int ret = -1;
	uint8_t *pbuf;
	int i;
	uint32_t len = 0;
	uint16_t ch = 0;
	uint8_t p[WIDTH_CH * HEIGHT];

	if (!attr)
		return RTS_RETURN(RTS_E_NULL_POINT);

	for (i = 0; i < strlen(show_txt); i++) {
		if (0x0e == ((uint8_t)show_txt[i]) >> 4) {
			i += 2;
			len += HEIGHT * WIDTH_CH;
		} else {
			len += HEIGHT * WIDTH;
		}
	}

	block = &attr->blocks[3];
	block->picture.length = len;
	pbuf = (uint8_t *)rts_malloc(len);
	if (!pbuf)
		return RTS_RETURN(RTS_E_NO_MEMORY);

	uint8_t *ptmp = pbuf;

	for (i = 0; i < strlen(show_txt); i++) {
		uint32_t char_len;

		if (0x0e == ((uint8_t)show_txt[i]) >> 4) {
			ch = (uint16_t)(show_txt[i] & 0x0f) << 12 |
			     (uint16_t)(show_txt[i + 1] & 0x3f) << 6 |
			     (uint16_t)(show_txt[i + 2] & 0x3f);
			i += 2;
			char_len = WIDTH_CH * HEIGHT;
		} else {
			ch = (uint16_t)show_txt[i];
			char_len = WIDTH * HEIGHT;
		}

		memset(p, 0, WIDTH_CH * HEIGHT);
		load_char(osd2, ch, p);
		memcpy(ptmp, p, char_len);
		ptmp += char_len;
	}

	__adjust_txt_pict(osd2, show_txt, pbuf, len);

	block->picture.pixel_fmt = RTS_PIX_FMT_RGBA2222;
	block->picture.pdata = pbuf;
	if (osd2->rotate) {
		block->rect.left = 400;
		block->rect.top = 0;
	} else {
		block->rect.left = 0;
		block->rect.top = 400;
	}

	if (osd2->rotate) {
		block->rect.right = block->rect.left + HEIGHT;
		block->rect.bottom = block->rect.top + len / HEIGHT;
	} else {
		block->rect.right = block->rect.left + len / HEIGHT;
		block->rect.bottom = block->rect.top + HEIGHT;
	}
	block->enable = 1;

	ret = rts_av_set_osd2_single(attr, 3);
	if (ret < 0)
		RTS_ERR("set osd2 fail, ret = %d\n", ret);

	rts_free(pbuf);

	return ret;
}

int set_osd2_color_table(void *osd2_info)
{
	struct osd2_info *osd2 = osd2_info;
	int ret;
	uint32_t val = 0x00ff00ff; /*green(from high to low: r, g, b, a)*/
	uint8_t r = 3; /*0b11*/
	uint8_t g = 3; /*0b11*/
	uint8_t b = 3; /*0b11*/
	uint8_t a = 3; /*0b11*/

	if (!osd2->attr)
		return RTS_RETURN(RTS_E_NULL_POINT);

	ret = rts_av_set_osd2_color_table(osd2->attr, RTS_PIX_FMT_RGBA2222,
			val, r, g, b, a);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("set osd2 color table fail\n");
		return RTS_RETURN(RTS_E_SAVE_FAIL);
	}

	if (rts_av_get_osd2_color_table(osd2->attr, RTS_PIX_FMT_RGBA2222,
			r, g, b, a) != val) {
		RTS_ERR("get and compare osd2 color table fail\n");
		return RTS_RETURN(RTS_E_CMP_FAIL);
	}

	return RTS_OK;
}

void update_osd2(void *osd2_info)
{
	char now_time[9] = "00:00:00";
	char now_date[11] = "2017:01:01";
	int ret;
	struct osd2_info *osd2 = osd2_info;
	struct text_info text_tm;
	struct text_info text_date;
	char patt[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', ':'};

	time_t now;
	struct tm tm = {0};
	static struct timeval tv_prev;
	static struct timeval tv;
	int elapse = 0;
	int flag = 0;
	static int isfirst = 1;
	int i;

	if (!osd2)
		return;

	FT_Init_FreeType(&osd2->library);              /* initialize library */
	/* error handling omitted */
	/* create face object */
	FT_New_Face(osd2->library, osd2->filename, 0, &osd2->face);
	FT_Set_Pixel_Sizes(osd2->face, PIXEL_SIZE, 0);

	image_pattern = (uint8_t *)
			rts_calloc(sizeof(patt), HEIGHT * WIDTH);
	if (!image_pattern) {
		RTS_ERR("%s malloc fail\n", __func__);
		ret = -1;
		goto exit;
	}

	for (i = 0; i < sizeof(patt); i++) {
		load_char(osd2, (uint16_t)patt[i],
			  image_pattern + WIDTH * HEIGHT * i);
	}

	ret = rts_av_query_osd2(osd2->stream.osd, &osd2->attr);
	if (ret < 0) {
		RTS_ERR("%s, query osd2 attr fail\n", __func__);
		goto exit;
	}

	while (!g_exit) {
		sleep(1);
		gettimeofday(&tv, NULL);
		elapse = (tv.tv_sec - tv_prev.tv_sec) * 1000
			 + (tv.tv_usec - tv_prev.tv_usec) / 1000;
		flag = abs(elapse) > 1.5 ? 1 : 0;
		tv_prev.tv_sec = tv.tv_sec;
		tv_prev.tv_usec = tv.tv_usec;

		now = time(NULL);
		localtime_r(&now, &tm);

		sprintf(now_time, "%02d:%02d:%02d",
			tm.tm_hour, tm.tm_min, tm.tm_sec);

		text_tm.text = now_time;
		text_tm.cnt = strlen(now_time);
		if (osd2->rotate) {
			text_tm.x = 0;
			text_tm.y = 0;
		} else {
			text_tm.x = 0;
			text_tm.y = 200;
		}

		if (isfirst) {
			set_osd2_color_table(osd2);
			set_osd2_text(osd2);
			isfirst = 0;
		}

		if (tm.tm_sec && !flag)
			goto next;

		if (tm.tm_min && !flag)
			goto next;

		if (tm.tm_hour && !flag)
			goto next;

		sprintf(now_date, "%04d:%02d:%02d",
			tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);

		text_date.text = now_date;
		if (osd2->rotate) {
			text_date.x = 200;
			text_date.y = 0;
		} else {
			text_date.x = 0;
			text_date.y = 0;
		}
		text_date.cnt = strlen(now_date);

		ret = set_osd2_timedate(osd2, &text_date, 1);
		if (ret < 0) {
			RTS_ERR("%s, set osd2 attr fail\n", __func__);
			goto exit;
		}
next:
		ret = set_osd2_timedate(osd2, &text_tm, 0);
		if (ret < 0) {
			RTS_ERR("%s, set osd2 attr fail\n", __func__);
			goto exit;
		}
	}
exit:
	RTS_SAFE_RELEASE(osd2->attr, rts_av_release_osd2);
	RTS_SAFE_DELETE(image_pattern);
	FT_Done_Face(osd2->face);
	FT_Done_FreeType(osd2->library);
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
	int ret = -1;
	int c;
	int number = 0;
	FILE *pfile = NULL;
	PthreadPool tpool = NULL;
	struct osd2_info osd2;
	int isp_id;
	char filename[128];

	if (argc < 2) {
		printf("please assgin the type of font\n");
		printf("use -h to get help info\n");
		return -1;
	}

	rts_set_log_mask(RTS_LOG_MASK_CONS);

	while ((c = getopt_long(argc, argv,
				":hf:e:", longopts, NULL)) != -1) {
		switch (c) {
		case 'h':
			print_help_info();
			return RTS_OK;
		case 'f':
			strcpy(osd2.filename, optarg);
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

	if (!osd2.filename) {
		RTS_INFO("please assign font file\n");
		return RTS_OK;
	}

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	ret = rts_av_init();
	if (ret) {
		RTS_ERR("rts_av_init fail\n");
		return ret;
	}

	isp_id = 0;

	ret = create_strm(&stream);
	if (ret < 0) {
		RTS_ERR("create stream fail,ret = %d\n", ret);
		goto exit;
	}
	osd2.stream = stream;

	tpool = rts_pthreadpool_init(1);
	if (!tpool) {
		ret = -1;
		goto exit;
	}

	rts_av_enable_chn(osd2.stream.isp);
	rts_av_enable_chn(osd2.stream.enc);
	rts_av_enable_chn(osd2.stream.osd);

	rts_av_start_recv(osd2.stream.enc);

	osd2.rotate = ROTATE_SET;
	rts_pthreadpool_add_task(tpool, update_osd2, &osd2, NULL);

	sprintf(filename, "out.%s", rts_enc_name);
	pfile = fopen(filename, "wb");
	while (!g_exit) {
		usleep(1000);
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
	RTS_SAFE_RELEASE(tpool, rts_pthreadpool_destroy);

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
