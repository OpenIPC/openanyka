// SPDX-License-Identifier: MIT
/* libakaudiofilter/fft_asm_wrap.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>

/* SDK fft_asm_wrap.o: data, in the stock object's order */
union c_sd_ak_fftc_asm_u { const void *w[4]; char bytes[16]; };
union c_sd_ak_fft_asm_f1_u { const void *w[4]; char bytes[16]; };
union c_sd_ak_fft_asm_u { const void *w[4]; char bytes[16]; };

int ak_fft_asm_init(void);
void ak_fft_asm_destroy(void);
void ak_ifft_asm(void *arg0, short *input, void *output);
void ak_ifftc_asm(void *arg0, void *input, void *output);
void ak_ifft_asm_f1(void *arg0, short *input, void *output);
static int maximize_range(short *in, short *out);
void ak_fft_asm_f1(void *arg0, short *input, short *output);
void ak_fft_asm(void *arg0, short *input, short *output);
void ak_fftc_asm(void *arg0, short *input, short *output);

extern union c_sd_ak_fftc_asm_u c_sd_ak_fftc_asm;
extern union c_sd_ak_fft_asm_f1_u c_sd_ak_fft_asm_f1;
extern union c_sd_ak_fft_asm_u c_sd_ak_fft_asm;
extern void ifftprehandle_arm9e(short *output, short *input, int length);
extern void ifftmixradix_16_arm9e(void *output, void *input, unsigned int length);
extern void ifftprehandle_arm9e_f1(short *output, short *input, int length);
static int maximize_range(short *in, short *out);
extern void mixradixfft_16_arm9e(short *output, short *input, unsigned int length);
extern void fftposthandle_arm9e_f1(short *output, short *input, int length);
extern void fftposthandle_arm9e(short *output, short *input, int length);

int ak_fft_asm_init(void)
{
    return 0;
}

void ak_fft_asm_destroy(void)
{
}

void ak_ifft_asm(void *arg0, short *input, void *output)
{
    short tmp[256];

    (void)arg0;
    ifftprehandle_arm9e(tmp, input, 0x80);
    ifftmixradix_16_arm9e(output, tmp, 0x100);
}

void ak_ifftc_asm(void *arg0, void *input, void *output)
{
    (void)arg0;
    ifftmixradix_16_arm9e(output, input, 0x100);
}

void ak_ifft_asm_f1(void *arg0, short *input, void *output)
{
    short tmp[256];

    (void)arg0;
    ifftprehandle_arm9e_f1(tmp, input, 0x80);
    ifftmixradix_16_arm9e(output, tmp, 0x100);
}

static int maximize_range(short *in, short *out)
{
	int i;
	short maxv;
	short minv;
	short peak;
	int shift;

	maxv = 0;
	minv = 0;
	for (i = 0; i < 256; i++) {
		short sample = in[i];

		if (sample > maxv)
			maxv = sample;
		else if (sample < minv)
			minv = sample;
	}
	peak = (short)-minv;
	if (maxv > peak)
		peak = maxv;
	shift = 0;
	if (peak != 0 && peak <= 16000) {
		do {
			peak = (short)(peak << 1);
			shift++;
		} while (peak <= 16000);
	}
	for (i = 0; i < 256; i++)
		out[i] = (short)(in[i] << shift);
	return shift;
}

/* Fixed 256-sample real FFT. Handle is unused. Input is scaled into a stack
 * buffer; the f1 post-step writes 258 shorts (DC imag at [1], Nyquist imag
 * at [257]), and those 258 spectrum shorts are rescaled. */
void ak_fft_asm_f1(void *arg0, short *input, short *output)
{
	short scaled[256];
	short tmp[256];
	int shift;
	int i;
	int bias;

	(void)arg0;
	shift = maximize_range(input, scaled);
	mixradixfft_16_arm9e(tmp, scaled, 0x80);
	fftposthandle_arm9e_f1(output, tmp, 0x80);
	bias = (1 << shift) >> 1;
	for (i = 0; i < 258; i++)
		output[i] = (short)(((int)output[i] + bias) >> shift);
}

/* Fixed 256-sample real FFT. Handle is unused. Input is scaled into a stack
 * buffer; only the 256 packed spectrum shorts are rescaled. */
void ak_fft_asm(void *arg0, short *input, short *output)
{
	short scaled[256];
	short tmp[256];
	int shift;
	int i;
	int bias;

	(void)arg0;
	shift = maximize_range(input, scaled);
	mixradixfft_16_arm9e(tmp, scaled, 0x80);
	fftposthandle_arm9e(output, tmp, 0x80);
	bias = (1 << shift) >> 1;
	for (i = 0; i < 256; i++)
		output[i] = (short)(((int)output[i] + bias) >> shift);
}

void ak_fftc_asm(void *arg0, short *input, short *output)
{
	short tmp[256];
	int shift;
	int i;
	int bias;

	(void)arg0;
	shift = maximize_range(input, tmp);
	mixradixfft_16_arm9e(output, tmp, 0x80);
	bias = (1 << shift) >> 1;
	for (i = 0; i < 256; i++)
		output[i] = (short)(((int)output[i] + bias) >> shift);
}

union c_sd_ak_fftc_asm_u c_sd_ak_fftc_asm = { { (const void *)ak_fft_asm_init, (const void *)ak_fft_asm_destroy, (const void *)ak_fftc_asm, (const void *)ak_ifftc_asm } };
union c_sd_ak_fft_asm_f1_u c_sd_ak_fft_asm_f1 = { { (const void *)ak_fft_asm_init, (const void *)ak_fft_asm_destroy, (const void *)ak_fft_asm_f1, (const void *)ak_ifft_asm_f1 } };
union c_sd_ak_fft_asm_u c_sd_ak_fft_asm = { { (const void *)ak_fft_asm_init, (const void *)ak_fft_asm_destroy, (const void *)ak_fft_asm, (const void *)ak_ifft_asm } };

/* hidden in the stock object */
__asm__(".hidden ak_fft_asm_init");
__asm__(".hidden ak_fft_asm_destroy");
__asm__(".hidden ak_ifft_asm");
__asm__(".hidden ak_ifftc_asm");
__asm__(".hidden ak_ifft_asm_f1");
__asm__(".hidden ak_fft_asm_f1");
__asm__(".hidden ak_fft_asm");
__asm__(".hidden ak_fftc_asm");
