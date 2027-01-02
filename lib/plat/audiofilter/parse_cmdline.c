// SPDX-License-Identifier: MIT
/* libakaudiofilter/parse_cmdline.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */

void sd_parse_cmdline(char *cmdline, char **argv, char *args, int *argc, int *arg_bytes);

void sd_parse_cmdline(char *cmdline, char **argv, char *args, int *argc,
		      int *arg_bytes)
{
	char **argv_cursor;
	char *src;
	char *arg;
	int in_quote;
	int copy;
	unsigned int nslash;
	unsigned char c;

	*arg_bytes = 0;
	*argc = 1;
	if (argv == 0) {
		argv_cursor = 0;
	} else {
		argv_cursor = argv + 1;
		*argv = args;
	}

	in_quote = 0;
	src = cmdline;
	for (;;) {
		c = (unsigned char)*src;
		if (c == '"') {
			src++;
			in_quote ^= 1;
		} else {
			src++;
			(*arg_bytes)++;
			if (args != 0) {
				*args = (char)c;
				args++;
			}
			if (c == 0) {
				src--;
				break;
			}
		}
		if (in_quote)
			continue;
		if (c != ' ' && c != '\t')
			continue;
		if (args != 0)
			args[-1] = 0;
		break;
	}

	in_quote = 0;
	for (;;) {
		c = (unsigned char)*src;
		if (c == 0)
			break;
		if (c == ' ' || c == '\t') {
			do {
				src++;
				c = (unsigned char)*src;
			} while (c == ' ' || c == '\t');
			if (c == 0)
				break;
		}
		if (argv_cursor != 0) {
			*argv_cursor = args;
			argv_cursor++;
		}
		(*argc)++;
		arg = src;
		for (;;) {
			c = (unsigned char)*arg;
			if (c == '\\') {
				src = arg + 1;
				nslash = 1;
				while ((unsigned char)*src == '\\') {
					src++;
					nslash++;
				}
				c = (unsigned char)*src;
				if (c != '"') {
					copy = 1;
				} else if (nslash & 1) {
					copy = 1;
					nslash >>= 1;
				} else {
					goto handle_quote;
				}
			} else if (c == '"') {
				src = arg;
				nslash = 0;
handle_quote:
				if (in_quote != 0 && (unsigned char)src[1] == '"') {
					src++;
					copy = 1;
				} else {
					in_quote ^= 1;
					copy = 0;
				}
				nslash >>= 1;
			} else {
				src = arg;
				copy = 1;
				nslash = 0;
			}

			while (nslash != 0) {
				nslash--;
				if (args != 0) {
					*args = '\\';
					args++;
				}
				(*arg_bytes)++;
			}

			c = (unsigned char)*src;
			if (c == 0)
				break;
			if (in_quote == 0 && (c == ' ' || c == '\t'))
				break;
			if (copy) {
				if (args != 0) {
					*args = (char)c;
					args++;
				}
				(*arg_bytes)++;
			}
			arg = src + 1;
		}
		if (args != 0) {
			*args = 0;
			args++;
		}
		(*arg_bytes)++;
	}

	if (argv_cursor != 0)
		*argv_cursor = 0;
	(*argc)++;
}

/* hidden in the stock object */
__asm__(".hidden sd_parse_cmdline");
