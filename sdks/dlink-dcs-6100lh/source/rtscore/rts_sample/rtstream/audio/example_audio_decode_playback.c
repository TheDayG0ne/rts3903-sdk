/*
 * Realtek Semiconductor Corp.
 *
 * example_audio_decode_playback.c
 *
 * Copyright (C) 2017      Ming Qian<ming_qian@realsil.com.cn>
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <signal.h>
#include <rtscamkit.h>
#include <rts_queue.h>
#include <rtsavapi.h>
#include <rtsaudio.h>
#include <getopt.h>

struct option longopts[] = {
	{"help", no_argument, NULL, 'h'},
	{0, 0, 0, 0}
};

struct __decode_info {
	int decode;
	int resample;
	int playback;
	uint32_t chunk_bytes;
	FILE *fin;
	struct rts_audio_attr attr;
	struct rts_av_buffer *buffers[2];
	Queue idles;
	int end;
};

static int g_exit;
static void Termination(int sign)
{
	g_exit = 1;
}

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n");
	fprintf(stdout, "\tdecode ulaw audio file and play\n");
	fprintf(stdout, "USAGE:\n");
	fprintf(stdout, "\texample_audio_decode_playback [FILE]...\n");
	fprintf(stdout, "EXAMPLE:\n");
	fprintf(stdout, "\texample_audio_decode_playback test.ulaw\n");
}


void recycle_buffer(void *master, struct rts_av_buffer *buffer)
{
	struct __decode_info *info = master;

	if (g_exit)
		return;

	buffer->bytesused = 0;
	buffer->timestamp = 0;
	rts_queue_push_back(info->idles, rts_av_get_buffer(buffer));
}

int start_decode(struct __decode_info *info)
{
	struct rts_av_profile profile;
	int i;
	int ret;

	RTS_ASSERT(info);

	info->decode = rts_av_create_audio_decode_chn();
	if (RTS_IS_ERR(info->decode)) {
		RTS_ERR("create audio decode chn fail, ret = %d\n",
			info->decode);
		ret = info->decode;
		return ret;
	}

	rts_av_get_profile(info->decode, &profile);
	profile.fmt = RTS_A_FMT_ULAW;
	ret = rts_av_set_profile(info->decode, &profile);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("set decode fail, ret = %d\n", ret);
		goto error;
	}

	info->resample = rts_av_create_audio_resample_chn(info->attr.rate,
							  info->attr.format,
							  info->attr.channels);
	if (RTS_IS_ERR(info->resample)) {
		RTS_ERR("create audio resample chn fail, ret = %d\n",
			info->resample);
		ret = info->resample;
		goto error;
	}
	info->playback = rts_av_create_audio_playback_chn(&info->attr);
	if (RTS_IS_ERR(info->playback)) {
		RTS_ERR("create audio playback chn fail, ret = %d\n",
			info->playback);
		ret = info->playback;
		goto error;
	}

	ret = rts_av_bind(info->decode, info->resample);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("bind decode and resample fail\n");
		goto error;
	}
	ret = rts_av_bind(info->resample, info->playback);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("bind resample and playback fail\n");
		goto error;
	}

	rts_av_enable_chn(info->decode);
	rts_av_enable_chn(info->resample);
	rts_av_enable_chn(info->playback);

	rts_av_start_send(info->decode);

	for (i = 0; i < RTS_ARRAY_SIZE(info->buffers); i++) {
		struct rts_av_buffer *buffer =
				rts_av_get_buffer(info->buffers[i]);

		rts_av_set_buffer_callback(buffer, info, recycle_buffer);
		RTS_SAFE_RELEASE(buffer, rts_av_put_buffer);
	}

	return RTS_OK;
error:
	RTS_SAFE_CLOSE(info->decode, rts_av_destroy_chn);
	RTS_SAFE_CLOSE(info->resample, rts_av_destroy_chn);
	RTS_SAFE_CLOSE(info->playback, rts_av_destroy_chn);
	return ret;
}

void stop_decode(struct __decode_info *info)
{
	int i;

	rts_av_stop_send(info->decode);
	rts_av_stop_recv(info->resample);

	rts_av_disable_chn(info->decode);
	rts_av_disable_chn(info->resample);
	rts_av_disable_chn(info->playback);

	RTS_SAFE_CLOSE(info->decode, rts_av_destroy_chn);
	RTS_SAFE_CLOSE(info->resample, rts_av_destroy_chn);
	RTS_SAFE_CLOSE(info->playback, rts_av_destroy_chn);

	for (i = 0; i < RTS_ARRAY_SIZE(info->buffers); i++)
		rts_av_set_buffer_callback(info->buffers[i], NULL, NULL);
}

int test_decode(struct __decode_info *info)
{
	struct rts_av_buffer *buffer = NULL;
	int ret;

	RTS_ASSERT(info);

	if (rts_queue_empty(info->idles))
		return RTS_OK;

	buffer = rts_queue_pop(info->idles);

	if (!feof(info->fin)) {
		ret = fread(buffer->vm_addr, 1, info->chunk_bytes, info->fin);
		if (ret == 0)
			return RTS_OK;

		buffer->bytesused = ret;
		buffer->timestamp = 0;
	} else if (info->end == 0) {
		info->end = 1;
		buffer->bytesused = 0;
		buffer->timestamp = 0;
	} else {
		return RTS_OK;
	}

	rts_av_send(info->decode, buffer);
	RTS_SAFE_RELEASE(buffer, rts_av_put_buffer);

	return RTS_OK;
}

int clear_decode_info(struct __decode_info *info)
{
	int i;

	RTS_ASSERT(info);

	for (i = 0; i < RTS_ARRAY_SIZE(info->buffers); i++)
		rts_av_set_buffer_callback(info->buffers[i], NULL, NULL);

	if (info->idles) {
		rts_queue_clear(info->idles,
				(cleanup_item_func)rts_av_put_buffer);
		RTS_SAFE_RELEASE(info->idles, rts_queue_destroy);
	}

	for (i = 0; i < RTS_ARRAY_SIZE(info->buffers); i++)
		RTS_SAFE_RELEASE(info->buffers[i], rts_av_delete_buffer);

	return RTS_OK;
}

int init_decode_info(struct __decode_info *info)
{
	int i;
	int ret;

	RTS_ASSERT(info);

	snprintf(info->attr.dev_node, sizeof(info->attr.dev_node), "hw:0,1");
	info->attr.channels = 2;
	info->attr.rate = 16000;
	info->attr.format = 16;
	info->chunk_bytes = 512;

	info->idles = rts_queue_init();
	if (!info->idles)
		return RTS_RETURN(RTS_E_NO_MEMORY);

	for (i = 0; i < RTS_ARRAY_SIZE(info->buffers); i++) {
		info->buffers[i] = rts_av_new_buffer(info->chunk_bytes);
		if (!info->buffers[i]) {
			ret = RTS_RETURN(RTS_E_NO_MEMORY);
			goto exit;
		}
	}
	return RTS_OK;
exit:
	clear_decode_info(info);
	return ret;
}

int main(int argc, char *argv[])
{
	struct __decode_info info;
	int finish = 0;
	int ret;
	int c;

	signal(SIGINT, Termination);
	signal(SIGTERM, Termination);

	rts_set_log_mask(RTS_LOG_MASK_CONS);

	if (argc < 2) {
		RTS_INFO("please assign ulaw file\n");
		RTS_INFO("use -h to get help info\n");
		return RTS_OK;
	}

	while ((c = getopt_long(argc, argv,
				":h", longopts, NULL)) != -1) {
		switch (c) {
		case 'h':
			print_help_info();
			return RTS_OK;
		}
	}
	memset(&info, 0, sizeof(info));
	info.decode = -1;
	info.resample = -1;
	info.playback = -1;
	info.end = 0;

	ret = rts_av_init();
	if (RTS_IS_ERR(ret))
		return ret;

	info.fin = fopen(argv[1], "rb");
	if (!info.fin) {
		RTS_ERR("fail to open %s: %s\n",
			argv[1], strerror(errno));
		ret = RTS_RETURN(RTS_E_OPEN_FAIL);
		goto exit;
	}

	ret = init_decode_info(&info);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("init info fail, ret = %d\n", ret);
		goto exit1;
	}

	ret = start_decode(&info);
	if (RTS_IS_ERR(ret)) {
		RTS_ERR("start decode fail, ret = %d\n", ret);
		goto exit2;
	}

	fseek(info.fin, 0x3a, SEEK_SET);
	while (!g_exit) {
		test_decode(&info);

		if (feof(info.fin) && rts_av_is_idle(info.playback))
			finish++;
		else
			finish = 0;

		if (finish >= 30) {
			usleep(1000 * 1000 * 1);
			RTS_INFO("finish\n");
			g_exit = 1;
		}

		usleep(1000);
	}

	stop_decode(&info);
exit2:
	clear_decode_info(&info);
exit1:
	RTS_SAFE_RELEASE(info.fin, fclose);
exit:
	rts_av_release();

	return ret;
}
