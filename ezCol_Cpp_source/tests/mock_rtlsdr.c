/* Test-only stand-in for librtlsdr (not part of the program): behaviour set by MOCK_RTL_FAIL and MOCK_RTL_RATE. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static const char *f(void) { const char *e = getenv("MOCK_RTL_FAIL"); return e ? e : ""; }
static uint32_t rate_set = 0, freq_set = 0; static int gain = 0; static unsigned s = 1;
uint32_t rtlsdr_get_device_count(void) { return 1; }
const char *rtlsdr_get_device_name(uint32_t i) { (void)i; return "Mock RTL-SDR"; }
int rtlsdr_open(void **d, uint32_t i) { (void)i; *d = (void *)1; return 0; }
int rtlsdr_close(void *d) { (void)d; fprintf(stdout, "MOCK close\n"); return 0; }
int rtlsdr_set_sample_rate(void *d, uint32_t r) { (void)d; if (strstr(f(), "rate")) return -1; rate_set = r; return 0; }
uint32_t rtlsdr_get_sample_rate(void *d) { (void)d; const char *e = getenv("MOCK_RTL_RATE"); return e ? (uint32_t)atol(e) : rate_set; }
int rtlsdr_set_center_freq(void *d, uint32_t fr) { (void)d; if (strstr(f(), "freq")) return -1; freq_set = fr; return 0; }
uint32_t rtlsdr_get_center_freq(void *d) { (void)d; return freq_set; }
int rtlsdr_set_tuner_gain_mode(void *d, int m) { (void)d; (void)m; return strstr(f(), "gainmode") ? -1 : 0; }
int rtlsdr_get_tuner_gains(void *d, int *g) { (void)d; static const int gs[3] = {0, 200, 496}; if (g) memcpy(g, gs, sizeof gs); return 3; }
int rtlsdr_set_tuner_gain(void *d, int g) { (void)d; if (strstr(f(), "gainset")) return -1; gain = g; return 0; }
int rtlsdr_get_tuner_gain(void *d) { (void)d; return gain; }
int rtlsdr_reset_buffer(void *d) { (void)d; return 0; }
int rtlsdr_read_sync(void *d, void *buf, int len, int *n) {
    (void)d; static long reads = 0;
    if (strstr(f(), "read") && ++reads > 3) return -1;
    unsigned char *b = (unsigned char *)buf; for (int i = 0; i < len; i++) { s = s * 1103515245u + 12345u; b[i] = (unsigned char)(127 + ((s >> 16) & 15)); }
    *n = len; return 0;
}
int rtlsdr_set_bias_tee(void *d, int on) { (void)d; fprintf(stdout, "MOCK bias tee %s\n", on ? "on" : "off"); return 0; }
