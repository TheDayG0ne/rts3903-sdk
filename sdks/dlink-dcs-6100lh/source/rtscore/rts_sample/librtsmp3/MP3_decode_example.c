#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "rtsmp3.h"

FILE *infile, *outfile;

clock_t starttime, endtime;

int64_t gettime(void)
{
	struct timeval tv;

	gettimeofday(&tv, NULL);

	return (int64_t)tv.tv_sec * 1000000 + tv.tv_usec;
}

int main(int argc, char **argv)
{
	int InLen, OutLen, Consumed, /* Frame = 0, */ ID3 = 1, ID3_Len = 0;
	void *pSrcBuf, *pDstBuf, *pMP3;

	int index = 0;
	int64_t time0, time1;
	long long Totaltime = 0;

	pMP3 = MP3Decoder_API_context_Create();

	if (pMP3 == 0) {
		printf("Obj create fail! %08x\n", pMP3);
		return 1;
	}

	InLen = MP3Decoder_API_Get_Min_InputLen();
	OutLen = MP3Decoder_API_Get_Min_OutputLen();

	pSrcBuf = (void *)malloc(InLen * sizeof(char));
	pDstBuf = (void *)malloc(OutLen * sizeof(short));

	infile = fopen(argv[1], "rb");
	outfile = fopen(argv[2], "wb");

	if (!infile) {
		printf("Error opening file: %s\n", argv[1]);
		return 1;
	}

	if (!outfile) {
		printf("Error opening file: %s\n", argv[2]);
		return 1;
	}

	Consumed = InLen;				/* First frame */

	while (1) {
		if (Consumed)
			InLen = fread(pSrcBuf, sizeof(char), Consumed, infile);

		/* Check and get ID3 header length */
		while (ID3 != 0) {
			ID3_Len = MP3Decoder_API_ID3Header_Check(pMP3,
								pSrcBuf, InLen);

			ID3 = MP3Decoder_API_Get_ID3(pMP3);

			if (ID3 == 0) {	/*
					 * No ID3 header presents and the sync
					 * word of first mp3 frame is found.
					 */

				if (ID3_Len) {	/*
						 * ID3_Len means the length
						 * of redundant data in
						 * this case.
						 */

					/*
					 * Drop redundant data
					 * before the sync word.
					 */
					memcpy(pSrcBuf,
					(pSrcBuf + ID3_Len), (InLen-ID3_Len));

					/*
					 * Fill up the whole input buffer
					 * and put the sync word to the
					 * first byte of input buffer.
					 */
					fread((pSrcBuf+InLen-ID3_Len),
						sizeof(char), ID3_Len, infile);
				}

				/* Back to the decode process */
				break;
			} else if (ID3 == 1) {	/*
						 * ID3 header is found
						 * and need to be drop.
						 */

				while (ID3_Len >= InLen) {
					ID3_Len -= InLen;

					InLen = fread(pSrcBuf, sizeof(char),
							Consumed, infile);
					if (InLen <= 0) { /*
							   * Out of data
							   * before find the
							   * sync word.
							   */
						printf("Not a mp3 file !!\n");
						goto MP3_Free;
					}
				}

				/*
				 * There may be multiple ID3 header in one
				 * mp3 file. Need to check until ID3 == 0
				 */
				memcpy(pSrcBuf, (pSrcBuf + ID3_Len),
							(InLen-ID3_Len));

				fread((pSrcBuf+InLen-ID3_Len), sizeof(char),
							ID3_Len, infile);
			} else { /*
				  * Neither ID3 header and sync
				  * word are found. Useless data.
				  */
				InLen = fread(pSrcBuf, sizeof(char), Consumed,
									infile);

				if (InLen <= 0)	{ /*
						   * Out of data before
						   * find the sync word.
						   */
					printf("Not a mp3 file !!\n");
					goto MP3_Free;
				}
			}
		}

		time0 = gettime();
		OutLen = MP3Decoder_API_Process(pMP3, pSrcBuf, pDstBuf, InLen);
		time1 = gettime();
		Totaltime += (time1 - time0);

		if (Totaltime < 0) {
			printf("Time overflow , index = %d\n", index++);
			Totaltime = 0;
		}

		if (OutLen <= 0)
			break;

		/* printf("Frame #%d\n", Frame++); */

		Consumed = MP3Decoder_API_Get_ByteConsume(pMP3);

		fwrite(pDstBuf, sizeof(short), OutLen, outfile);
	}

	Totaltime /= 1000;
	/* printf("Total frame number = %d\n" , Frame); */
	printf("Total time = %lld\n", Totaltime);
	printf("SampleRate = %d\n", MP3Decoder_API_Get_SampleRate(pMP3));
	printf("Channel number = %d\n", MP3Decoder_API_Get_Channels(pMP3));
	printf("Bit rate = %d\n", MP3Decoder_API_Get_BitRate(pMP3));
	printf("Bit per sample = %d\n", MP3Decoder_API_Get_SampleBits(pMP3));
	printf("Output length = %d\n", MP3Decoder_API_Get_OutputLen(pMP3));

MP3_Free:
	MP3Decoder_API_free(pMP3);

	if (pSrcBuf) {
		free(pSrcBuf);
		pSrcBuf = 0;
	}

	if (pDstBuf) {
		free(pDstBuf);
		pDstBuf = 0;
	}

	fclose(infile);
	fclose(outfile);

	return 0;
}
