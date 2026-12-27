#include <stdio.h>
#include <stdlib.h>

#include "RT_AecNs_API.h"
#include "AecNs_Parameters.h"

/*!
* Both mic and spk file are stereo but only 1 channel data are used.
* char *MicInFileName = "aec_mic.pcm";
* char *SpkInFileName = "aec_spk.pcm";
* char *OutFileName = "aec_out.pcm";
*/

#define Input_Resolution		AecNs_Resolution
#define Limiter(x)			((x) >= 32767 ? 32767 : ((x) <= -32768 ? -32768 : (x)))

#define IO_BLOCK_LEN			(256)

FILE *SpkInFile;
FILE *MicInFile;
FILE *OutFile;

short spkPcmbuf[IO_BLOCK_LEN * 2];
short micPcmbuf[IO_BLOCK_LEN * 2];
short OutPcmBuf[IO_BLOCK_LEN * 2];

long LspkPcmbuf[IO_BLOCK_LEN * 2];
long LmicPcmbuf[IO_BLOCK_LEN * 2];
long LOutPcmBuf[IO_BLOCK_LEN * 2];

void *AecNs_API;

int main(int argc, char **argv)
{
	int i , count = 0;

	int SpenOn = 1;
	int AecOn  = 1;
	int Spkdelay = 0;
	int Micdelay = 0;

	int inBufferBytes , outBufferBytes;

	long *Micbufs[2];
	long *Spkbufs[2];

	Micbufs[0] = LmicPcmbuf;
	Micbufs[1] = NULL;
	Spkbufs[0] = LspkPcmbuf;
	Spkbufs[1] = NULL;

	MicInFile = fopen(argv[1], "rb");
	SpkInFile = fopen(argv[2], "rb");
	OutFile = fopen(argv[3], "wb");

	if (!MicInFile || !SpkInFile || !OutFile)
		return 0;

	AecNs_Para0 Para0;
	AecNs_Para1 Para1;
	AecNs_Para2 Para2;

	/* Create object */

	AecNs_API = RTAecNs_API_context_Create(16000);

	if (!AecNs_API)
		return 0;

	/* Set parameters */

	Para0.Enable = AecOn;
	Para1.Enable = SpenOn;

	Para2.SpkDelay = Spkdelay;
	Para2.MicDelay = Micdelay;

	/* Set AEC Enable */

	RTAecNs_API_Set(AecNs_API, &Para0, 4, 0);

	/* Set NS Enable */

	RTAecNs_API_Set(AecNs_API, &Para1, 4, 1);

	/* Set AEC signal delay(in msec) */

	RTAecNs_API_Set(AecNs_API, &Para2, 4, 2);

	while (1) {
		inBufferBytes = fread(spkPcmbuf, sizeof(short), IO_BLOCK_LEN * 2, SpkInFile) / 2;
		if (inBufferBytes < IO_BLOCK_LEN)
			break;

		outBufferBytes = fread(micPcmbuf, sizeof(short), IO_BLOCK_LEN * 2, MicInFile) / 2;
		if (outBufferBytes < IO_BLOCK_LEN)
			break;

		/* Only use 1 channel datas , the value must shift to [32-Input_Resolution , Input_Resolution] */
		for (i = 0; i < IO_BLOCK_LEN; i++) {
			Spkbufs[0][i] = (long)(spkPcmbuf[2 * i]) << (Input_Resolution - 15);
			Micbufs[0][i] = (long)(micPcmbuf[2 * i]) << (Input_Resolution - 15);
		}

		RTAecNs_API_Process(AecNs_API, Micbufs, Spkbufs, LOutPcmBuf);

		/* Copy mono output to stereo file */
		for (i = 0; i < IO_BLOCK_LEN; i++) {
			OutPcmBuf[2 * i] = (short)(Limiter((LOutPcmBuf[i] >> (Input_Resolution - 15))));
			OutPcmBuf[2 * i + 1] = (short)(Limiter((LOutPcmBuf[i] >> (Input_Resolution - 15))));
		}

		fwrite(OutPcmBuf, sizeof(short), IO_BLOCK_LEN * 2, OutFile);
		count++;
	}

	fclose(OutFile);
	fclose(SpkInFile);
	fclose(MicInFile);

	/* Free object */
	RTAecNs_API_free(AecNs_API);

	printf("Total frame = %d\n", count);

	return 0;
}
