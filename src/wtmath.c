/*
Copyright (c) 2018, Rafat Hussain
*/
#include <stdint.h>
#include "wtmath.h"

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L && !defined(__cplusplus)
#define WAVELIB_RESTRICT restrict
#elif defined(_MSC_VER) && _MSC_VER >= 1400
#define WAVELIB_RESTRICT __restrict
#elif defined(__GNUC__) || defined(__clang__)
#define WAVELIB_RESTRICT __restrict__
#else
#define WAVELIB_RESTRICT
#endif

static int ranges_disjoint(const double *a, int len_a, const double *b, int len_b) {
	uintptr_t a0 = (uintptr_t)a;
	uintptr_t a1 = a0 + (uintptr_t)(len_a > 0 ? len_a : 0) * sizeof(double);
	uintptr_t b0 = (uintptr_t)b;
	uintptr_t b1 = b0 + (uintptr_t)(len_b > 0 ? len_b : 0) * sizeof(double);
	return (a1 <= b0) || (b1 <= a0);
}

static void dwt_interior_unit(const double * WAVELIB_RESTRICT inp,
                              const double * WAVELIB_RESTRICT lpd,
                              const double * WAVELIB_RESTRICT hpd,
                              int len_avg,
                              double * WAVELIB_RESTRICT cA,
                              double * WAVELIB_RESTRICT cD,
                              int i_start, int i_end, int t_offset) {
	int i, l;

	if (len_avg == 8) {
		double lp[8], hp[8];
		for (l = 0; l < 8; ++l) {
			lp[l] = lpd[l];
			hp[l] = hpd[l];
		}
		for (i = i_start; i + 4 <= i_end; i += 4) {
			const double *p = inp + 2 * i + t_offset;
			double sa0 = 0.0, sa1 = 0.0, sa2 = 0.0, sa3 = 0.0;
			double sd0 = 0.0, sd1 = 0.0, sd2 = 0.0, sd3 = 0.0;
			for (l = 0; l < 8; ++l) {
				double fl = lp[l];
				double fh = hp[l];
				double s0 = p[-l];
				double s1 = p[2 - l];
				double s2 = p[4 - l];
				double s3 = p[6 - l];
				sa0 += fl * s0; sa1 += fl * s1; sa2 += fl * s2; sa3 += fl * s3;
				sd0 += fh * s0; sd1 += fh * s1; sd2 += fh * s2; sd3 += fh * s3;
			}
			cA[i]     = sa0; cA[i + 1] = sa1; cA[i + 2] = sa2; cA[i + 3] = sa3;
			cD[i]     = sd0; cD[i + 1] = sd1; cD[i + 2] = sd2; cD[i + 3] = sd3;
		}
		for (; i < i_end; ++i) {
			const double *p = inp + 2 * i + t_offset;
			double sum_a = 0.0, sum_d = 0.0;
			for (l = 0; l < 8; ++l) {
				double s = p[-l];
				sum_a += lp[l] * s;
				sum_d += hp[l] * s;
			}
			cA[i] = sum_a;
			cD[i] = sum_d;
		}
		return;
	}

	for (i = i_start; i + 4 <= i_end; i += 4) {
		const double *p = inp + 2 * i + t_offset;
		double sa0 = 0.0, sa1 = 0.0, sa2 = 0.0, sa3 = 0.0;
		double sd0 = 0.0, sd1 = 0.0, sd2 = 0.0, sd3 = 0.0;
		for (l = 0; l < len_avg; ++l) {
			double fl = lpd[l];
			double fh = hpd[l];
			double s0 = p[-l];
			double s1 = p[2 - l];
			double s2 = p[4 - l];
			double s3 = p[6 - l];
			sa0 += fl * s0; sa1 += fl * s1; sa2 += fl * s2; sa3 += fl * s3;
			sd0 += fh * s0; sd1 += fh * s1; sd2 += fh * s2; sd3 += fh * s3;
		}
		cA[i]     = sa0; cA[i + 1] = sa1; cA[i + 2] = sa2; cA[i + 3] = sa3;
		cD[i]     = sd0; cD[i + 1] = sd1; cD[i + 2] = sd2; cD[i + 3] = sd3;
	}
	for (; i < i_end; ++i) {
		const double *p = inp + 2 * i + t_offset;
		double sum_a = 0.0, sum_d = 0.0;
		for (l = 0; l < len_avg; ++l) {
			double s = p[-l];
			sum_a += lpd[l] * s;
			sum_d += hpd[l] * s;
		}
		cA[i] = sum_a;
		cD[i] = sum_d;
	}
}

static void idwt_interior_unit(const double * WAVELIB_RESTRICT cA,
                               const double * WAVELIB_RESTRICT cD,
                               const double * WAVELIB_RESTRICT lpr,
                               const double * WAVELIB_RESTRICT hpr,
                               int l2,
                               double * WAVELIB_RESTRICT X,
                               int i_start, int i_end) {
	int i, l, k;

	if (l2 == 4) {
		double lp[8], hp[8];
		for (l = 0; l < 8; ++l) {
			lp[l] = lpr[l];
			hp[l] = hpr[l];
		}
		for (i = i_start; i + 4 <= i_end; i += 4) {
			double sm[4] = {0.0, 0.0, 0.0, 0.0};
			double sn[4] = {0.0, 0.0, 0.0, 0.0};
			for (l = 0; l < 4; ++l) {
				int t = 2 * l;
				const double *pa = cA + (i - l);
				const double *pd = cD + (i - l);
				double l0 = lp[t], h0 = hp[t];
				double l1 = lp[t + 1], h1 = hp[t + 1];
				for (k = 0; k < 4; ++k) {
					sm[k] += l0 * pa[k] + h0 * pd[k];
					sn[k] += l1 * pa[k] + h1 * pd[k];
				}
			}
			X[2 * i]     = sm[0]; X[2 * i + 1] = sn[0];
			X[2 * i + 2] = sm[1]; X[2 * i + 3] = sn[1];
			X[2 * i + 4] = sm[2]; X[2 * i + 5] = sn[2];
			X[2 * i + 6] = sm[3]; X[2 * i + 7] = sn[3];
		}
		for (; i < i_end; ++i) {
			double sum_m = 0.0, sum_n = 0.0;
			for (l = 0; l < 4; ++l) {
				int t = 2 * l;
				double a = cA[i - l];
				double d = cD[i - l];
				sum_m += lp[t] * a + hp[t] * d;
				sum_n += lp[t + 1] * a + hp[t + 1] * d;
			}
			X[2 * i]     = sum_m;
			X[2 * i + 1] = sum_n;
		}
		return;
	}

	for (i = i_start; i + 4 <= i_end; i += 4) {
		double sm[4] = {0.0, 0.0, 0.0, 0.0};
		double sn[4] = {0.0, 0.0, 0.0, 0.0};
		for (l = 0; l < l2; ++l) {
			int t = 2 * l;
			const double *pa = cA + (i - l);
			const double *pd = cD + (i - l);
			double l0 = lpr[t], h0 = hpr[t];
			double l1 = lpr[t + 1], h1 = hpr[t + 1];
			for (k = 0; k < 4; ++k) {
				sm[k] += l0 * pa[k] + h0 * pd[k];
				sn[k] += l1 * pa[k] + h1 * pd[k];
			}
		}
		X[2 * i]     = sm[0]; X[2 * i + 1] = sn[0];
		X[2 * i + 2] = sm[1]; X[2 * i + 3] = sn[1];
		X[2 * i + 4] = sm[2]; X[2 * i + 5] = sn[2];
		X[2 * i + 6] = sm[3]; X[2 * i + 7] = sn[3];
	}
	for (; i < i_end; ++i) {
		double sum_m = 0.0, sum_n = 0.0;
		for (l = 0; l < l2; ++l) {
			int t = 2 * l;
			double a = cA[i - l];
			double d = cD[i - l];
			sum_m += lpr[t] * a + hpr[t] * d;
			sum_n += lpr[t + 1] * a + hpr[t + 1] * d;
		}
		X[2 * i]     = sum_m;
		X[2 * i + 1] = sum_n;
	}
}

static void modwt_interior_unit(int M,
                                const double * WAVELIB_RESTRICT inp,
                                const double * WAVELIB_RESTRICT filt_l,
                                const double * WAVELIB_RESTRICT filt_h,
                                int len_avg,
                                double * WAVELIB_RESTRICT cA,
                                double * WAVELIB_RESTRICT cD,
                                int i_start, int len_cA) {
	int i, l, k;

	if (len_avg == 8) {
		double fl[8], fh[8];
		for (l = 0; l < 8; ++l) {
			fl[l] = filt_l[l];
			fh[l] = filt_h[l];
		}
		for (i = i_start; i + 4 <= len_cA; i += 4) {
			const double *p0 = inp + i;
			double sa[4], sd[4];
			for (k = 0; k < 4; ++k) {
				sa[k] = fl[0] * p0[k];
				sd[k] = fh[0] * p0[k];
			}
			for (l = 1; l < 8; ++l) {
				const double *pl = inp + (i - l * M);
				double cl = fl[l], ch = fh[l];
				for (k = 0; k < 4; ++k) {
					sa[k] += cl * pl[k];
					sd[k] += ch * pl[k];
				}
			}
			for (k = 0; k < 4; ++k) {
				cA[i + k] = sa[k];
				cD[i + k] = sd[k];
			}
		}
		for (; i < len_cA; ++i) {
			double sum_a = fl[0] * inp[i];
			double sum_d = fh[0] * inp[i];
			for (l = 1; l < 8; ++l) {
				double s = inp[i - l * M];
				sum_a += fl[l] * s;
				sum_d += fh[l] * s;
			}
			cA[i] = sum_a;
			cD[i] = sum_d;
		}
		return;
	}

	for (i = i_start; i + 4 <= len_cA; i += 4) {
		const double *p0 = inp + i;
		double cl0 = filt_l[0], ch0 = filt_h[0];
		double sa[4], sd[4];
		for (k = 0; k < 4; ++k) {
			sa[k] = cl0 * p0[k];
			sd[k] = ch0 * p0[k];
		}
		for (l = 1; l < len_avg; ++l) {
			const double *pl = inp + (i - l * M);
			double cl = filt_l[l], ch = filt_h[l];
			for (k = 0; k < 4; ++k) {
				sa[k] += cl * pl[k];
				sd[k] += ch * pl[k];
			}
		}
		for (k = 0; k < 4; ++k) {
			cA[i + k] = sa[k];
			cD[i + k] = sd[k];
		}
	}
	for (; i < len_cA; ++i) {
		double sum_a = filt_l[0] * inp[i];
		double sum_d = filt_h[0] * inp[i];
		for (l = 1; l < len_avg; ++l) {
			double s = inp[i - l * M];
			sum_a += filt_l[l] * s;
			sum_d += filt_h[l] * s;
		}
		cA[i] = sum_a;
		cD[i] = sum_d;
	}
}

static void imodwt_interior_unit(int M,
                                 const double * WAVELIB_RESTRICT cA,
                                 const double * WAVELIB_RESTRICT cD,
                                 const double * WAVELIB_RESTRICT filt_l,
                                 const double * WAVELIB_RESTRICT filt_h,
                                 int len_avg,
                                 double * WAVELIB_RESTRICT X,
                                 int vec_end) {
	int i, l, k;

	if (len_avg == 8) {
		double fl[8], fh[8];
		for (l = 0; l < 8; ++l) {
			fl[l] = filt_l[l];
			fh[l] = filt_h[l];
		}
		for (i = 0; i + 4 <= vec_end; i += 4) {
			const double *a0 = cA + i;
			const double *d0 = cD + i;
			double sum[4];
			for (k = 0; k < 4; ++k) {
				sum[k] = (fl[0] * a0[k]) + (fh[0] * d0[k]);
			}
			for (l = 1; l < 8; ++l) {
				const double *al = cA + (i + l * M);
				const double *dl = cD + (i + l * M);
				double cl = fl[l], ch = fh[l];
				for (k = 0; k < 4; ++k) {
					sum[k] += (cl * al[k]) + (ch * dl[k]);
				}
			}
			for (k = 0; k < 4; ++k) {
				X[i + k] = sum[k];
			}
		}
		for (; i < vec_end; ++i) {
			double sum = (fl[0] * cA[i]) + (fh[0] * cD[i]);
			for (l = 1; l < 8; ++l) {
				int idx = i + l * M;
				sum += (fl[l] * cA[idx]) + (fh[l] * cD[idx]);
			}
			X[i] = sum;
		}
		return;
	}

	for (i = 0; i + 4 <= vec_end; i += 4) {
		const double *a0 = cA + i;
		const double *d0 = cD + i;
		double cl0 = filt_l[0], ch0 = filt_h[0];
		double sum[4];
		for (k = 0; k < 4; ++k) {
			sum[k] = (cl0 * a0[k]) + (ch0 * d0[k]);
		}
		for (l = 1; l < len_avg; ++l) {
			const double *al = cA + (i + l * M);
			const double *dl = cD + (i + l * M);
			double cl = filt_l[l], ch = filt_h[l];
			for (k = 0; k < 4; ++k) {
				sum[k] += (cl * al[k]) + (ch * dl[k]);
			}
		}
		for (k = 0; k < 4; ++k) {
			X[i + k] = sum[k];
		}
	}
	for (; i < vec_end; ++i) {
		double sum = (filt_l[0] * cA[i]) + (filt_h[0] * cD[i]);
		for (l = 1; l < len_avg; ++l) {
			int idx = i + l * M;
			sum += (filt_l[l] * cA[idx]) + (filt_h[l] * cD[idx]);
		}
		X[i] = sum;
	}
}

static void swt_interior_unit(int M, int l2,
                              const double * WAVELIB_RESTRICT inp,
                              const double * WAVELIB_RESTRICT lpd,
                              const double * WAVELIB_RESTRICT hpd,
                              int lpd_len,
                              double * WAVELIB_RESTRICT cA,
                              double * WAVELIB_RESTRICT cD,
                              int i_start, int i_end) {
	int i, l, k;

	for (i = i_start; i + 4 <= i_end; i += 4) {
		double sa[4] = {0.0, 0.0, 0.0, 0.0};
		double sd[4] = {0.0, 0.0, 0.0, 0.0};
		for (l = 0; l < lpd_len; ++l) {
			const double *pl = inp + (i + l2 - l * M);
			double fl = lpd[l], fh = hpd[l];
			for (k = 0; k < 4; ++k) {
				sa[k] += fl * pl[k];
				sd[k] += fh * pl[k];
			}
		}
		for (k = 0; k < 4; ++k) {
			cA[i + k] = sa[k];
			cD[i + k] = sd[k];
		}
	}
	for (; i < i_end; ++i) {
		double sum_a = 0.0, sum_d = 0.0;
		int t = i + l2;
		for (l = 0; l < lpd_len; ++l) {
			double s = inp[t - l * M];
			sum_a += lpd[l] * s;
			sum_d += hpd[l] * s;
		}
		cA[i] = sum_a;
		cD[i] = sum_d;
	}
}

static void dwt_per_one_scalar(int i, const double *inp, int N,
                               const double *lpd, const double *hpd, int len_avg,
                               int l2, int isodd,
                               double *cA, double *cD, int istride, int ostride) {
	int l, idx, t, is, os;
	double sum_a = 0.0, sum_d = 0.0;

	t = 2 * i + l2;
	os = i * ostride;
	for (l = 0; l < len_avg; ++l) {
		idx = t - l;
		if (idx >= 0 && idx < N) {
			is = idx * istride;
		}
		else if (idx < 0 && isodd == 0) {
			is = (idx + N) * istride;
		}
		else if (idx < 0 && isodd == 1) {
			if (idx != -1) {
				is = (idx + N + 1) * istride;
			}
			else {
				is = (N - 1) * istride;
			}
		}
		else if (idx >= N && isodd == 0) {
			is = (idx - N) * istride;
		}
		else {
			if (idx != N) {
				is = (idx - (N + 1)) * istride;
			}
			else {
				is = (N - 1) * istride;
			}
		}
		sum_a += lpd[l] * inp[is];
		sum_d += hpd[l] * inp[is];
	}
	cA[os] = sum_a;
	cD[os] = sum_d;
}

void dwt_per_stride(double *inp, int N, double *lpd,double*hpd,int lpd_len,double *cA, int len_cA, double *cD, int istride, int ostride) {
	int l, l2, isodd, i, len_avg, i_start, i_end;

	len_avg = lpd_len;
	l2 = len_avg / 2;
	isodd = N % 2;

	i_start = (len_avg > l2) ? (len_avg - l2) / 2 : 0;
	i_end = (N > l2) ? (N - l2 + 1) / 2 : 0;
	if (i_start > len_cA) i_start = len_cA;
	if (i_end > len_cA) i_end = len_cA;
	if (i_end < i_start) i_end = i_start;

	for (i = 0; i < i_start; ++i) {
		dwt_per_one_scalar(i, inp, N, lpd, hpd, len_avg, l2, isodd, cA, cD, istride, ostride);
	}

	if (i_start < i_end) {
		if (istride == 1 && ostride == 1
		    && ranges_disjoint(cA, len_cA, inp, N)
		    && ranges_disjoint(cD, len_cA, inp, N)
		    && ranges_disjoint(cA, len_cA, lpd, len_avg)
		    && ranges_disjoint(cA, len_cA, hpd, len_avg)
		    && ranges_disjoint(cD, len_cA, lpd, len_avg)
		    && ranges_disjoint(cD, len_cA, hpd, len_avg)
		    && ranges_disjoint(cA, len_cA, cD, len_cA)) {
			dwt_interior_unit(inp, lpd, hpd, len_avg, cA, cD, i_start, i_end, l2);
		}
		else {
			for (i = i_start; i < i_end; ++i) {
				int t = 2 * i + l2;
				int os = i * ostride;
				double sum_a = 0.0, sum_d = 0.0;
				for (l = 0; l < len_avg; ++l) {
					double s = inp[(t - l) * istride];
					sum_a += lpd[l] * s;
					sum_d += hpd[l] * s;
				}
				cA[os] = sum_a;
				cD[os] = sum_d;
			}
		}
	}

	for (i = i_end; i < len_cA; ++i) {
		dwt_per_one_scalar(i, inp, N, lpd, hpd, len_avg, l2, isodd, cA, cD, istride, ostride);
	}
}

static void dwt_sym_one_scalar(int i, const double *inp, int N,
                               const double *lpd, const double *hpd, int len_avg,
                               double *cA, double *cD, int istride, int ostride) {
	int l, idx, t, is, os;
	double sum_a = 0.0, sum_d = 0.0;

	t = 2 * i + 1;
	os = i * ostride;
	for (l = 0; l < len_avg; ++l) {
		idx = t - l;
		if (idx >= 0 && idx < N) {
			is = idx * istride;
		}
		else if (idx < 0) {
			is = (-idx - 1) * istride;
		}
		else {
			is = (2 * N - idx - 1) * istride;
		}
		sum_a += lpd[l] * inp[is];
		sum_d += hpd[l] * inp[is];
	}
	cA[os] = sum_a;
	cD[os] = sum_d;
}

void dwt_sym_stride(double *inp, int N, double *lpd, double*hpd, int lpd_len, double *cA, int len_cA, double *cD, int istride, int ostride) {
	int i, l, len_avg, i_start, i_end;

	len_avg = lpd_len;
	i_start = (len_avg >= 2) ? (len_avg - 1) / 2 : 0;
	i_end = (N >= 2) ? N / 2 : 0;
	if (i_start > len_cA) i_start = len_cA;
	if (i_end > len_cA) i_end = len_cA;
	if (i_end < i_start) i_end = i_start;

	for (i = 0; i < i_start; ++i) {
		dwt_sym_one_scalar(i, inp, N, lpd, hpd, len_avg, cA, cD, istride, ostride);
	}

	if (i_start < i_end) {
		if (istride == 1 && ostride == 1
		    && ranges_disjoint(cA, len_cA, inp, N)
		    && ranges_disjoint(cD, len_cA, inp, N)
		    && ranges_disjoint(cA, len_cA, lpd, len_avg)
		    && ranges_disjoint(cA, len_cA, hpd, len_avg)
		    && ranges_disjoint(cD, len_cA, lpd, len_avg)
		    && ranges_disjoint(cD, len_cA, hpd, len_avg)
		    && ranges_disjoint(cA, len_cA, cD, len_cA)) {
			dwt_interior_unit(inp, lpd, hpd, len_avg, cA, cD, i_start, i_end, 1);
		}
		else {
			for (i = i_start; i < i_end; ++i) {
				int t = 2 * i + 1;
				int os = i * ostride;
				double sum_a = 0.0, sum_d = 0.0;
				for (l = 0; l < len_avg; ++l) {
					double s = inp[(t - l) * istride];
					sum_a += lpd[l] * s;
					sum_d += hpd[l] * s;
				}
				cA[os] = sum_a;
				cD[os] = sum_d;
			}
		}
	}

	for (i = i_end; i < len_cA; ++i) {
		dwt_sym_one_scalar(i, inp, N, lpd, hpd, len_avg, cA, cD, istride, ostride);
	}
}

void modwt_per_stride(int M, double *inp, int N, double *filt, int lpd_len, double *cA, int len_cA, double *cD, int istride, int ostride) {
	int l, i, t, len_avg, step, rem, span;
	const double *filt_l, *filt_h;
	(void)N;

	len_avg = lpd_len;
	if (len_cA <= 0 || len_avg <= 0) {
		return;
	}

	filt_l = filt;
	filt_h = filt + len_avg;
	step = M % len_cA;
	if (step < 0) {
		step += len_cA;
	}
	rem = len_cA - step;

	if (len_avg <= 1 || M == 0) {
		span = 0;
	}
	else if (M > 0 && M <= len_cA / (len_avg - 1)) {
		span = (len_avg - 1) * M;
	}
	else {
		span = len_cA;
	}

	for (i = 0; i < span; ++i) {
		int os = i * ostride;
		double x0 = inp[i * istride];
		double sum_a = filt_l[0] * x0;
		double sum_d = filt_h[0] * x0;
		t = i;
		for (l = 1; l < len_avg; ++l) {
			t = (t >= step) ? (t - step) : (t + rem);
			double s = inp[t * istride];
			sum_a += filt_l[l] * s;
			sum_d += filt_h[l] * s;
		}
		cA[os] = sum_a;
		cD[os] = sum_d;
	}

	if (span < len_cA) {
		if (istride == 1 && ostride == 1
		    && ranges_disjoint(cA, len_cA, inp, len_cA)
		    && ranges_disjoint(cD, len_cA, inp, len_cA)
		    && ranges_disjoint(cA, len_cA, filt, 2 * len_avg)
		    && ranges_disjoint(cD, len_cA, filt, 2 * len_avg)
		    && ranges_disjoint(cA, len_cA, cD, len_cA)) {
			modwt_interior_unit(M, inp, filt_l, filt_h, len_avg, cA, cD, span, len_cA);
		}
		else {
			for (i = span; i < len_cA; ++i) {
				int os = i * ostride;
				double x0 = inp[i * istride];
				double sum_a = filt_l[0] * x0;
				double sum_d = filt_h[0] * x0;
				for (l = 1; l < len_avg; ++l) {
					double s = inp[(i - l * M) * istride];
					sum_a += filt_l[l] * s;
					sum_d += filt_h[l] * s;
				}
				cA[os] = sum_a;
				cD[os] = sum_d;
			}
		}
	}
}

static void swt_per_one_scalar(int i, int M, const double *inp, int N,
                               const double *lpd, const double *hpd, int len_avg,
                               int l2, int isodd,
                               double *cA, int len_cA, double *cD, int istride, int ostride) {
	int l, j, t, is, os;
	double sum_a = 0.0, sum_d = 0.0;

	t = i + l2;
	os = i * ostride;
	l = -1;
	for (j = 0; j < len_avg; j += M) {
		l++;
		while (j >= len_cA) {
			j -= len_cA;
		}
		if ((t - j) >= l2 && (t - j) < N) {
			is = (t - j) * istride;
			sum_a += lpd[l] * inp[is];
			sum_d += hpd[l] * inp[is];
		}
		else if ((t - j) < l2 && (t - j) >= 0) {
			is = (t - j) * istride;
			sum_a += lpd[l] * inp[is];
			sum_d += hpd[l] * inp[is];
		}
		else if ((t - j) < 0) {
			is = (t - j + N) * istride;
			sum_a += lpd[l] * inp[is];
			sum_d += hpd[l] * inp[is];
		}
		else if ((t - j) >= N && isodd == 0) {
			is = (t - j - N) * istride;
			sum_a += lpd[l] * inp[is];
			sum_d += hpd[l] * inp[is];
		}
		else if ((t - j) >= N && isodd == 1) {
			if (t - l != N) {
				is = (t - j - (N + 1)) * istride;
				sum_a += lpd[l] * inp[is];
				sum_d += hpd[l] * inp[is];
			}
			else {
				is = (N - 1) * istride;
				sum_a += lpd[l] * inp[is];
				sum_d += hpd[l] * inp[N - 1];
			}
		}
	}
	cA[os] = sum_a;
	cD[os] = sum_d;
}

void swt_per_stride(int M, double *inp, int N, double *lpd, double*hpd, int lpd_len, double *cA, int len_cA, double *cD, int istride, int ostride) {
	int l, l2, isodd, i, len_avg, i_start, i_end;

	len_avg = M * lpd_len;
	l2 = len_avg / 2;
	isodd = N % 2;

	if (M > 0 && lpd_len > 0 && len_avg <= len_cA) {
		i_start = (lpd_len - 1) * M - l2;
		if (i_start < 0) i_start = 0;
		if (i_start > len_cA) i_start = len_cA;
		i_end = N - l2;
		if (i_end > len_cA) i_end = len_cA;
		if (i_end < i_start) i_end = i_start;

		for (i = 0; i < i_start; ++i) {
			swt_per_one_scalar(i, M, inp, N, lpd, hpd, len_avg, l2, isodd, cA, len_cA, cD, istride, ostride);
		}

		if (i_start < i_end) {
			if (istride == 1 && ostride == 1
			    && ranges_disjoint(cA, len_cA, inp, N)
			    && ranges_disjoint(cD, len_cA, inp, N)
			    && ranges_disjoint(cA, len_cA, lpd, lpd_len)
			    && ranges_disjoint(cA, len_cA, hpd, lpd_len)
			    && ranges_disjoint(cD, len_cA, lpd, lpd_len)
			    && ranges_disjoint(cD, len_cA, hpd, lpd_len)
			    && ranges_disjoint(cA, len_cA, cD, len_cA)) {
				swt_interior_unit(M, l2, inp, lpd, hpd, lpd_len, cA, cD, i_start, i_end);
			}
			else {
				for (i = i_start; i < i_end; ++i) {
					int t = i + l2;
					int os = i * ostride;
					double sum_a = 0.0, sum_d = 0.0;
					for (l = 0; l < lpd_len; ++l) {
						double s = inp[(t - l * M) * istride];
						sum_a += lpd[l] * s;
						sum_d += hpd[l] * s;
					}
					cA[os] = sum_a;
					cD[os] = sum_d;
				}
			}
		}

		for (i = i_end; i < len_cA; ++i) {
			swt_per_one_scalar(i, M, inp, N, lpd, hpd, len_avg, l2, isodd, cA, len_cA, cD, istride, ostride);
		}
		return;
	}

	for (i = 0; i < len_cA; ++i) {
		swt_per_one_scalar(i, M, inp, N, lpd, hpd, len_avg, l2, isodd, cA, len_cA, cD, istride, ostride);
	}
}

static void idwt_per_one_scalar(int i, const double *cA, int len_cA, const double *cD,
                                const double *lpr, const double *hpr, int len_avg, int l2,
                                double *X, int istride, int ostride) {
	int l, t, diff, is;
	int ms = (2 * i) * ostride;
	int ns = (2 * i + 1) * ostride;
	double sum_m = 0.0, sum_n = 0.0;

	for (l = 0; l < l2; ++l) {
		t = 2 * l;
		diff = i - l;
		if (diff >= 0 && diff < len_cA) {
			is = diff * istride;
		}
		else if (diff >= len_cA && diff < len_cA + len_avg - 1) {
			is = (diff - len_cA) * istride;
		}
		else if (diff < 0 && diff > -l2) {
			is = (len_cA + diff) * istride;
		}
		else {
			continue;
		}
		sum_m += lpr[t] * cA[is] + hpr[t] * cD[is];
		sum_n += lpr[t + 1] * cA[is] + hpr[t + 1] * cD[is];
	}
	X[ms] = sum_m;
	X[ns] = sum_n;
}

void idwt_per_stride(double *cA, int len_cA, double *cD, double *lpr, double *hpr, int lpr_len, double *X, int istride, int ostride) {
	int len_avg, i, l, l2, iters, i_start, i_end;

	len_avg = lpr_len;
	l2 = len_avg / 2;
	iters = len_cA + l2 - 1;

	i_start = (l2 > 0) ? (l2 - 1) : 0;
	i_end = len_cA;
	if (i_start > iters) i_start = iters;
	if (i_end > iters) i_end = iters;
	if (i_end < i_start) i_end = i_start;

	for (i = 0; i < i_start; ++i) {
		idwt_per_one_scalar(i, cA, len_cA, cD, lpr, hpr, len_avg, l2, X, istride, ostride);
	}

	if (i_start < i_end) {
		if (istride == 1 && ostride == 1
		    && ranges_disjoint(X, 2 * iters, cA, len_cA)
		    && ranges_disjoint(X, 2 * iters, cD, len_cA)
		    && ranges_disjoint(X, 2 * iters, lpr, len_avg)
		    && ranges_disjoint(X, 2 * iters, hpr, len_avg)) {
			idwt_interior_unit(cA, cD, lpr, hpr, l2, X, i_start, i_end);
		}
		else {
			for (i = i_start; i < i_end; ++i) {
				int ms = (2 * i) * ostride;
				int ns = (2 * i + 1) * ostride;
				double sum_m = 0.0, sum_n = 0.0;
				for (l = 0; l < l2; ++l) {
					int t = 2 * l;
					int is = (i - l) * istride;
					double a = cA[is], d = cD[is];
					sum_m += lpr[t] * a + hpr[t] * d;
					sum_n += lpr[t + 1] * a + hpr[t + 1] * d;
				}
				X[ms] = sum_m;
				X[ns] = sum_n;
			}
		}
	}

	for (i = i_end; i < iters; ++i) {
		idwt_per_one_scalar(i, cA, len_cA, cD, lpr, hpr, len_avg, l2, X, istride, ostride);
	}
}

static void idwt_sym_one_scalar(int i, const double *cA, int len_cA, const double *cD,
                                const double *lpr, const double *hpr, int l2,
                                double *X, int istride, int ostride) {
	int l, t, is;
	int ms = (2 * i) * ostride;
	int ns = (2 * i + 1) * ostride;
	double sum_m = 0.0, sum_n = 0.0;

	for (l = 0; l < l2; ++l) {
		t = 2 * l;
		if ((i - l) >= 0 && (i - l) < len_cA) {
			is = (i - l) * istride;
			sum_m += lpr[t] * cA[is] + hpr[t] * cD[is];
			sum_n += lpr[t + 1] * cA[is] + hpr[t + 1] * cD[is];
		}
	}
	X[ms] = sum_m;
	X[ns] = sum_n;
}

void idwt_sym_stride(double *cA, int len_cA, double *cD, double *lpr, double *hpr, int lpr_len, double *X, int istride, int ostride) {
	int len_avg, i, l, l2, i_start;

	len_avg = lpr_len;
	l2 = len_avg / 2;
	i_start = (l2 > 0) ? (l2 - 1) : 0;
	if (i_start > len_cA) i_start = len_cA;

	for (i = 0; i < i_start; ++i) {
		idwt_sym_one_scalar(i, cA, len_cA, cD, lpr, hpr, l2, X, istride, ostride);
	}

	if (i_start < len_cA) {
		if (istride == 1 && ostride == 1
		    && ranges_disjoint(X, 2 * len_cA, cA, len_cA)
		    && ranges_disjoint(X, 2 * len_cA, cD, len_cA)
		    && ranges_disjoint(X, 2 * len_cA, lpr, len_avg)
		    && ranges_disjoint(X, 2 * len_cA, hpr, len_avg)) {
			idwt_interior_unit(cA, cD, lpr, hpr, l2, X, i_start, len_cA);
		}
		else {
			for (i = i_start; i < len_cA; ++i) {
				int ms = (2 * i) * ostride;
				int ns = (2 * i + 1) * ostride;
				double sum_m = 0.0, sum_n = 0.0;
				for (l = 0; l < l2; ++l) {
					int t = 2 * l;
					int is = (i - l) * istride;
					double a = cA[is], d = cD[is];
					sum_m += lpr[t] * a + hpr[t] * d;
					sum_n += lpr[t + 1] * a + hpr[t + 1] * d;
				}
				X[ms] = sum_m;
				X[ns] = sum_n;
			}
		}
	}
}

void imodwt_per_stride(int M, double *cA, int len_cA, double *cD, double *filt,int lf,double *X,int istride, int ostride) {
	int len_avg, i, l, t, step, rem, span, vec_end;
	const double *filt_l, *filt_h;

	len_avg = lf;
	if (len_cA <= 0 || len_avg <= 0) {
		return;
	}

	filt_l = filt;
	filt_h = filt + len_avg;
	step = M % len_cA;
	if (step < 0) {
		step += len_cA;
	}
	rem = len_cA - step;

	if (len_avg <= 1 || M == 0) {
		span = 0;
	}
	else if (M > 0 && M <= len_cA / (len_avg - 1)) {
		span = (len_avg - 1) * M;
	}
	else {
		span = len_cA;
	}
	vec_end = (span < len_cA) ? (len_cA - span) : 0;

	if (vec_end > 0) {
		if (istride == 1 && ostride == 1
		    && ranges_disjoint(X, len_cA, cA, len_cA)
		    && ranges_disjoint(X, len_cA, cD, len_cA)
		    && ranges_disjoint(X, len_cA, filt, 2 * len_avg)) {
			imodwt_interior_unit(M, cA, cD, filt_l, filt_h, len_avg, X, vec_end);
		}
		else {
			for (i = 0; i < vec_end; ++i) {
				int os = i * ostride;
				int is0 = i * istride;
				double sum = (filt_l[0] * cA[is0]) + (filt_h[0] * cD[is0]);
				for (l = 1; l < len_avg; ++l) {
					int is = (i + l * M) * istride;
					sum += (filt_l[l] * cA[is]) + (filt_h[l] * cD[is]);
				}
				X[os] = sum;
			}
		}
	}

	for (i = vec_end; i < len_cA; ++i) {
		int os = i * ostride;
		int is0 = i * istride;
		double sum = (filt_l[0] * cA[is0]) + (filt_h[0] * cD[is0]);
		t = i;
		for (l = 1; l < len_avg; ++l) {
			t = (t < rem) ? (t + step) : (t - rem);
			int is = t * istride;
			sum += (filt_l[l] * cA[is]) + (filt_h[l] * cD[is]);
		}
		X[os] = sum;
	}
}

void idwt2_shift(int shift, int rows, int cols, double *lpr, double *hpr, int lf, double *A,double *H, double *V,double *D, double *oup) {
	int i, k, N, ir, ic, J, dim1, dim2;
	int istride, ostride;
	double *cL, *cH, *X_lp;


	N = rows > cols ? 2 * rows : 2 * cols;

	J = 1;
	dim1 = 2 * rows;
	dim2 = 2 * cols;

	X_lp = (double*)malloc(sizeof(double)* (N + 2 * lf - 1));
	cL = (double*)calloc(dim1*dim2, sizeof(double));
	cH = (double*)calloc(dim1*dim2, sizeof(double));

	ir = rows;
	ic = cols;
	istride = ic;
	ostride = 1;
	for (i = 0; i < ic; ++i) {
		idwt_per_stride(A+i, ir, H+i, lpr, hpr, lf, X_lp, istride, ostride);

		for (k = lf / 2 - 1; k < 2 * ir + lf / 2 - 1; ++k) {
			cL[(k - lf / 2 + 1)*ic + i] = X_lp[k];
		}

		idwt_per_stride(V+i, ir, D+i, lpr, hpr, lf, X_lp, istride, ostride);

		for (k = lf / 2 - 1; k < 2 * ir + lf / 2 - 1; ++k) {
			cH[(k - lf / 2 + 1)*ic + i] = X_lp[k];
		}
	}
	ir *= 2;
	istride = 1;
	ostride = 1;

	for (i = 0; i < ir; ++i) {
		idwt_per_stride(cL + i*ic, ic, cH + i*ic, lpr, hpr, lf, X_lp, istride, ostride);

		for (k = lf / 2 - 1; k < 2 * ic + lf / 2 - 1; ++k) {
			oup[(k - lf / 2 + 1) + i*ic * 2] = X_lp[k];
		}
	}
	ic *= 2;


	if (shift == -1) {
		//Save the last column
		for (i = 0; i < ir; ++i) {
			cL[i] = oup[(i + 1)*ic - 1];
		}
		// Save the last row
		memcpy(cH, oup + (ir - 1)*ic, sizeof(double)*ic);
		for (i = ir - 1; i > 0; --i) {
			memcpy(oup + i*ic + 1, oup + (i - 1)*ic, sizeof(double)*(ic - 1));
		}
		oup[0] = cL[ir - 1];
		for (i = 1; i < ir; ++i) {
			oup[i*ic] = cL[i - 1];
		}

		for (i = 1; i < ic; ++i) {
			oup[i] = cH[i - 1];
		}
	}


	free(X_lp);
	free(cL);
	free(cH);

}

int upsamp(double *x, int lenx, int M, double *y) {
	int N, i, j, k;

	if (M < 0) {
		return -1;
	}

	if (M == 0) {
		for (i = 0; i < lenx; ++i) {
			y[i] = x[i];
		}
		return lenx;
	}

	N = M * (lenx - 1) + 1;
	j = 1;
	k = 0;

	for (i = 0; i < N; ++i) {
		j--;
		y[i] = 0.0;
		if (j == 0) {
			y[i] = x[k];
			k++;
			j = M;
		}
	}

	return N;
}

int upsamp2(double *x, int lenx, int M, double *y) {
	int N, i, j, k;
	// upsamp2 returns even numbered output. Last value is set to zero
	if (M < 0) {
		return -1;
	}

	if (M == 0) {
		for (i = 0; i < lenx; ++i) {
			y[i] = x[i];
		}
		return lenx;
	}

	N = M * lenx;
	j = 1;
	k = 0;

	for (i = 0; i < N; ++i) {
		j--;
		y[i] = 0.0;
		if (j == 0) {
			y[i] = x[k];
			k++;
			j = M;
		}
	}

	return N;
}

int downsamp(double *x, int lenx, int M, double *y) {
	int N, i;

	if (M < 0) {
		return -1;
	}
	if (M == 0) {
		for (i = 0; i < lenx; ++i) {
			y[i] = x[i];
		}
		return lenx;
	}

	N = (lenx - 1) / M + 1;

	for (i = 0; i < N; ++i) {
		y[i] = x[i*M];
	}

	return N;
}
/*
int per_ext(double *sig, int len, int a,double *oup) {
	int i,len2;
	// oup is of length len + (len%2) + 2 * a
	for (i = 0; i < len; ++i) {
		oup[a + i] = sig[i];
	}
	len2 = len;
	if ((len % 2) != 0) {
		len2 = len + 1;
		oup[a + len] = sig[len - 1];
	}
	for (i = 0; i < a; ++i) {
		oup[a-1-i] = sig[len - 1 - i];
		oup[len2 + a + i] = sig[i];
	}

	return len2;

}
*/

int per_ext(double *sig, int len, int a, double *oup) {
	int i, len2;
	double temp1;
	double temp2;
	for (i = 0; i < len; ++i) {
		oup[a + i] = sig[i];
	}
	len2 = len;
	if ((len % 2) != 0) {
		len2 = len + 1;
		oup[a + len] = sig[len - 1];
	}
	for (i = 0; i < a; ++i) {
		temp1 = oup[a + i];
		temp2 = oup[a + len2 - 1 - i];
		oup[a - 1 - i] = temp2;
		oup[len2 + a + i] = temp1;
	}
	return len2;
}
/*
int symm_ext(double *sig, int len, int a, double *oup) {
	int i, len2;
	// oup is of length len + 2 * a
	for (i = 0; i < len; ++i) {
		oup[a + i] = sig[i];
	}
	len2 = len;
	for (i = 0; i < a; ++i) {
		oup[a - 1 - i] = sig[i];
		oup[len2 + a + i] = sig[len - 1 - i];
	}

	return len2;

}
*/

int symm_ext(double *sig, int len, int a, double *oup) {
	int i, len2;
	double temp1;
	double temp2;
	// oup is of length len + 2 * a
	for (i = 0; i < len; ++i) {
		oup[a + i] = sig[i];
	}
	len2 = len;
	for (i = 0; i < a; ++i) {
		temp1 = oup[a + i];
		temp2 = oup[a + len2 - 1 - i];
		oup[a - 1 - i] = temp1;
		oup[len2 + a + i] = temp2;
	}

	return len2;

}

static int isign(int N) {
	int M;
	if (N >= 0) {
		M = 1;
	}
	else {
		M = -1;
	}

	return M;
}

static int iabs(int N) {
	if (N >= 0) {
		return N;
	}
	else {
		return -N;
	}
}

void circshift(double *array, int N, int L) {
	int i;
	double *temp;
	if (iabs(L) > N) {
		L = isign(L) * (iabs(L) % N);
	}
	if (L < 0) {
		L = (N + L) % N;
	}

	temp = (double*)malloc(sizeof(double) * L);

	for (i = 0; i < L; ++i) {
		temp[i] = array[i];
	}

	for (i = 0; i < N - L; ++i) {
		array[i] = array[i + L];
	}

	for (i = 0; i < L; ++i) {
		array[N - L + i] = temp[i];
	}

	free(temp);
}

int testSWTlength(int N, int J) {
	int ret,div,i;
	ret = 1;

	div = 1;
	for (i = 0; i < J; ++i) {
		div *= 2;
	}

	if (N % div) {
		ret = 0;
	}

	return ret;

}

int wmaxiter(int sig_len, int filt_len) {
	int lev;
	double temp;

	temp = log((double)sig_len / ((double)filt_len - 1.0)) / log(2.0);
	lev = (int)temp;

	return lev;
}

static double entropy_s(double *x,int N) {
  int i;
  double val,x2;

  val = 0.0;

  for(i = 0; i < N; ++i) {
    if (x[i] != 0) {
      x2 = x[i] * x[i];
      val -= x2 * log(x2);
    }
  }
  return val;
}

static double entropy_t(double *x,int N, double t) {
  int i;
  double val,x2;
  if (t < 0) {
    printf("Threshold value must be >= 0");
    exit(1);
  }
  val = 0.0;

  for(i = 0; i < N; ++i) {
    x2 = fabs(x[i]);
    if (x2 > t) {
      val += 1;
    }

  }

  return val;

}

static double entropy_n(double *x,int N,double p) {
  int i;
  double val,x2;
  if (p < 1) {
    printf("Norm power value must be >= 1");
    exit(1);
  }
  val = 0.0;
  for(i = 0; i < N; ++i) {
    x2 = fabs(x[i]);
    val += pow(x2,(double)p);

  }

  return val;
}

static double entropy_l(double *x,int N) {
  int i;
  double val,x2;

  val = 0.0;

  for(i = 0; i < N; ++i) {
    if (x[i] != 0) {
      x2 = x[i] * x[i];
      val += log(x2);
    }
  }
  return val;
}

double costfunc(double *x, int N ,char *entropy,double p) {
	double val;

	if (!strcmp(entropy, "shannon")) {
		val = entropy_s(x, N);
	}
	else if (!strcmp(entropy, "threshold")) {
		val = entropy_t(x, N,p);
	}
	else if (!strcmp(entropy, "norm")) {
		val = entropy_n(x, N,p);
	}
	else if (!strcmp(entropy, "logenergy") || !strcmp(entropy, "log energy") || !strcmp(entropy, "energy")) {
		val = entropy_l(x, N);
	}
	else {
		printf("Entropy must be one of shannon, threshold, norm or energy");
		exit(-1);
	}

	return val;
}
