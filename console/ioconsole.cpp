#include "mini_printf.h"

static int itoa_dec(char* buf, int val)
{
    char tmp[32]; int i = 0, j = 0;
    if (val == 0) { buf[0] = '0'; return 1; }
    int neg = val < 0;
    if (neg) val = -val;
    while (val) { tmp[i++] = '0' + (val % 10); val /= 10; }
    if (neg) tmp[i++] = '-';
    while (i--) buf[j++] = tmp[i];
    return j;
}

static int itoa_udec(char* buf, unsigned int val)
{
    char tmp[32]; int i = 0, j = 0;
    if (val == 0) { buf[0] = '0'; return 1; }
    while (val) { tmp[i++] = '0' + (val % 10); val /= 10; }
    while (i--) buf[j++] = tmp[i];
    return j;
}

static int itoa_hex(char* buf, unsigned long long val, int upper)
{
    char tmp[32]; int i = 0, j = 0;
    const char* hex = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    if (val == 0) { buf[0] = '0'; return 1; }
    while (val) { tmp[i++] = hex[val & 0xF]; val >>= 4; }
    while (i--) buf[j++] = tmp[i];
    return j;
}

static int copy_str(char* dst, const char* src)
{
    int len = 0;
    if (!src) src = "(null)";
    while (*src) { *dst++ = *src++; len++; }
    return len;
}

static int ftoa(char* buf, double val, int precision)
{
    char* start = buf;
    if (val < 0) { *buf++ = '-'; val = -val; }
    int int_part = (int)val;
    buf += itoa_udec(buf, int_part);
    *buf++ = '.';
    double frac = val - (double)int_part;
    for (int i = 0; i < precision; i++) { frac *= 10.0; int digit = (int)frac; *buf++ = '0' + digit; frac -= digit; }
    return (int)(buf - start);
}

static char* apply_padding(char* out, const char* str, int str_len, int width, int left_align, char pad_char)
{
    int pad = (width > str_len) ? width - str_len : 0;

    if (left_align) {
        for (int i = 0; i < str_len; i++) *out++ = str[i];
        for (int i = 0; i < pad; i++) *out++ = pad_char;
    }
    else {
        for (int i = 0; i < pad; i++) *out++ = pad_char;
        for (int i = 0; i < str_len; i++) *out++ = str[i];
    }

    return out;
}

int print_console(const char* fmt, ...)
{
    char buffer[1024];
    char* out = buffer;

    va_list args;
    va_start(args, fmt);

    for (const char* p = fmt; *p; ++p)
    {
        if (*p != '%') { *out++ = *p; continue; }
        ++p;

        int left_align = 0, zero_pad = 0, width = 0;

        // flags
        while (*p == '-' || *p == '0') {
            if (*p == '-') left_align = 1;
            if (*p == '0') zero_pad = 1;
            ++p;
        }

        // width
        while (*p >= '0' && *p <= '9') {
            width = width * 10 + (*p - '0');
            ++p;
        }

        // specifier
        char temp[64]; int len = 0;
        switch (*p)
        {
        case 'd': len = itoa_dec(temp, va_arg(args, int)); break;
        case 'u': len = itoa_udec(temp, va_arg(args, unsigned int)); break;
        case 'x': len = itoa_hex(temp, va_arg(args, unsigned int), 0); break;
        case 'X': len = itoa_hex(temp, va_arg(args, unsigned int), 1); break;
        case 'p':
            temp[0] = '0'; temp[1] = 'x';
            len = 2 + itoa_hex((temp + 2), (unsigned long long)va_arg(args, void*), 0);
            break;
        case 'c': temp[0] = (char)va_arg(args, int); len = 1; break;
        case 's': len = copy_str(temp, va_arg(args, const char*)); break;
        case 'f': len = ftoa(temp, va_arg(args, double), 6); break;
        case '%': temp[0] = '%'; len = 1; break;
        default: temp[0] = *p; len = 1; break;
        }

        char pad_char = (zero_pad && !left_align) ? '0' : ' ';
        out = apply_padding(out, temp, len, width, left_align, pad_char);
    }

    va_end(args);

    DWORD written;
    WriteConsoleA(GetStdHandle(STD_OUTPUT_HANDLE), buffer, (DWORD)(out - buffer), &written, NULL);
    return (int)(out - buffer);
}