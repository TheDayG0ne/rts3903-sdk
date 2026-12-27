/*!
 * Realtek Semiconductor Corp.
 *
 * example/example_get_raw_pict.c
 *
 * Copyright (C) 2018      Mona mao<Mona_mao@realsil.com.cn>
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
#include <rtscamkit.h>
#include <rtsutils.h>
#include <getopt.h>

struct option longopts[] = {
	{"fmt", required_argument, NULL, 'f'},
	{"save", no_argument, NULL, 's'},
	{0, 0, 0, 0},
};

void print_help_info(void)
{
	fprintf(stdout, "DESCRIPTION:\n\n");
	fprintf(stdout, "--save | -s		save raw frame as test.raw\n");
	fprintf(stdout, "--fmt | -f <fmt>	set raw format\n");
	fprintf(stdout, "example:\n");
	fprintf(stdout, "\texample_get_raw_pict -f 1 -s\n");
}

static int __get_raw_frame(int fmt, int save)
{
	struct rts_raw_t *praw = NULL;
	FILE *pfile = NULL;
	int ret = RTS_OK;

	ret = rts_init_raw(fmt, &praw);
	if (RTS_IS_ERR(ret)) {
		printf("Failed to init raw,ret =%d\n", ret);
		return ret;
	}

	ret = rts_get_raw_frame(praw);
	if (RTS_IS_ERR(ret)) {
		printf("Failed to get raw frame,ret = %d\n", ret);
		goto exit;
	}

	if (save) {
		pfile = fopen("test.raw", "wb+");
		if (!pfile) {
			printf("Failed to open test.raw\n");
			ret = RTS_RETURN(RTS_E_OPEN_FAIL);
			goto exit;
		}

		fwrite(praw->header, 1, RTS_RAW_HEADER_LENGTH, pfile);
		fwrite(praw->pdata, 1, praw->length, pfile);
	}
exit:
	RTS_SAFE_RELEASE(praw, rts_release_raw);
	RTS_SAFE_RELEASE(pfile, fclose);
	return ret;
}

int main(int argc, char *argv[])
{
	int c;
	int fmt = 0;
	int save = 0;

	while ((c = getopt_long(argc, argv,
				":hf:s", longopts, NULL)) != -1) {
		switch (c) {
		case 'h':
			print_help_info();
			return RTS_OK;
		case 'f':
			fmt = (int)strtol(optarg, NULL, 0);
			break;
		case 's':
			save = 1;
			break;
		case ':':
			printf("required argument : -%c\n", optopt);
			return RTS_RETURN(RTS_E_LESS_DATA);
		case '?':
			printf("invalid param: -%c\n", optopt);
			return RTS_RETURN(RTS_E_INVALID_ARG);
		default:
			break;
		}
	}

	if (argc < 2) {
		printf("need more parameters\n");
		printf("use -h to get help info\n");
		return -1;
	}

	return __get_raw_frame(fmt, save);
}
