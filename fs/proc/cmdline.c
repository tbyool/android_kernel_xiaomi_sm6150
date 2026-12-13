// SPDX-License-Identifier: GPL-2.0
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#include <asm/setup.h>
#include <linux/namei.h>
#include <linux/path.h>
#include <linux/sched.h>
#include <linux/string.h>

#ifdef CONFIG_INITRAMFS_IGNORE_SKIP_FLAG
#define INITRAMFS_STR_FIND "skip_initramf"
#define INITRAMFS_STR_REPLACE "want_initramf"
#define INITRAMFS_STR_LEN (sizeof(INITRAMFS_STR_FIND) - 1)
#endif

#if defined(CONFIG_CMDLINE_HWC_IS_SKU) || defined(CONFIG_CMDLINE_HWC_IS_PRODUCT_SKU)
#define HWC_STR_FIND "androidboot.hwc="
#define HWC_STR_LEN (sizeof(HWC_STR_FIND) - 1)
#endif

#ifdef CONFIG_CMDLINE_HWC_IS_SKU
#define SKU_STR_INSERT " androidboot.hardware.sku="
#endif

#ifdef CONFIG_CMDLINE_HWC_IS_PRODUCT_SKU
#define PRODUCT_SKU_STR_INSERT " androidboot.product.hardware.sku="
#endif

static char proc_command_line[COMMAND_LINE_SIZE];
static char proc_command_line_sanitized[COMMAND_LINE_SIZE];
static bool cmdline_sanitize_active;

static void cmdline_replace_token(char *buf, size_t cap,
				  const char *old_tok, const char *new_tok)
{
	char *pos;
	size_t old_len = strlen(old_tok);
	size_t new_len = strlen(new_tok);
	size_t cur_len;

	while ((pos = strstr(buf, old_tok)) != NULL) {
		cur_len = strlen(buf);
		if (cur_len - old_len + new_len + 1 > cap)
			break;
		memmove(pos + new_len, pos + old_len,
			cur_len - (size_t)(pos - buf) - old_len + 1);
		memcpy(pos, new_tok, new_len);
	}
}

static void cmdline_ensure_token(char *buf, size_t cap,
				 const char *key_prefix, const char *kv)
{
	size_t cur_len, kv_len;

	if (strstr(buf, key_prefix))
		return;
	cur_len = strlen(buf);
	kv_len = strlen(kv);
	if (cur_len + 1 + kv_len + 1 > cap)
		return;
	if (cur_len > 0 && buf[cur_len - 1] != ' ')
		buf[cur_len++] = ' ';
	memcpy(buf + cur_len, kv, kv_len + 1);
}

static bool cmdline_sanitize_enabled(void)
{
	struct path path;

	if (cmdline_sanitize_active)
		return true;

	if (!current->fs)
		return false;

	if (!kern_path("/dev/__properties__", LOOKUP_FOLLOW, &path)) {
		path_put(&path);
		cmdline_sanitize_active = true;
	}

	return cmdline_sanitize_active;
}

static void proc_command_line_init(void)
{
#ifdef CONFIG_INITRAMFS_IGNORE_SKIP_FLAG
	char *offset_addr;
#endif
#if defined(CONFIG_CMDLINE_HWC_IS_SKU) || defined(CONFIG_CMDLINE_HWC_IS_PRODUCT_SKU)
	char *hwc_offset_addr;
	char hwc_value[8] = "";
#endif

	strlcpy(proc_command_line, saved_command_line, sizeof(proc_command_line));

#ifdef CONFIG_INITRAMFS_IGNORE_SKIP_FLAG
	char *offset_addr;
	offset_addr = strstr(proc_command_line, INITRAMFS_STR_FIND);
	if (offset_addr)
		memcpy(offset_addr, INITRAMFS_STR_REPLACE, INITRAMFS_STR_LEN);
#endif

#if defined(CONFIG_CMDLINE_HWC_IS_SKU) || defined(CONFIG_CMDLINE_HWC_IS_PRODUCT_SKU)
	hwc_offset_addr = strstr(proc_command_line, HWC_STR_FIND);
#endif

#ifdef CONFIG_CMDLINE_HWC_IS_SKU
	if (hwc_offset_addr) {
		size_t len = min_t(size_t, strcspn(hwc_offset_addr + HWC_STR_LEN, " "),
				   sizeof(hwc_value) - 1);
		memcpy(hwc_value, hwc_offset_addr + HWC_STR_LEN, len);
		hwc_value[len] = '\0';
		strlcat(proc_command_line, SKU_STR_INSERT, sizeof(proc_command_line));
		strlcat(proc_command_line, hwc_value, sizeof(proc_command_line));
	}
#endif

#ifdef CONFIG_CMDLINE_HWC_IS_PRODUCT_SKU
	if (hwc_offset_addr) {
		size_t len = min_t(size_t, strcspn(hwc_offset_addr + HWC_STR_LEN, " "),
				   sizeof(hwc_value) - 1);
		memcpy(hwc_value, hwc_offset_addr + HWC_STR_LEN, len);
		hwc_value[len] = '\0';
		strlcat(proc_command_line, PRODUCT_SKU_STR_INSERT, sizeof(proc_command_line));
		strlcat(proc_command_line, hwc_value, sizeof(proc_command_line));
	}
#endif

	strlcpy(proc_command_line_sanitized, proc_command_line,
		sizeof(proc_command_line_sanitized));
	cmdline_replace_token(proc_command_line_sanitized,
			      sizeof(proc_command_line_sanitized),
			      "androidboot.verifiedbootstate=orange",
			      "androidboot.verifiedbootstate=green");
	cmdline_replace_token(proc_command_line_sanitized,
			      sizeof(proc_command_line_sanitized),
			      "androidboot.verifiedbootstate=yellow",
			      "androidboot.verifiedbootstate=green");
	cmdline_replace_token(proc_command_line_sanitized,
			      sizeof(proc_command_line_sanitized),
			      "androidboot.vbmeta.device_state=unlocked",
			      "androidboot.vbmeta.device_state=locked");
	cmdline_replace_token(proc_command_line_sanitized,
			      sizeof(proc_command_line_sanitized),
			      "androidboot.flash.locked=0",
			      "androidboot.flash.locked=1");
	cmdline_replace_token(proc_command_line_sanitized,
			      sizeof(proc_command_line_sanitized),
			      "androidboot.veritymode=disabled",
			      "androidboot.veritymode=enforcing");
	cmdline_ensure_token(proc_command_line_sanitized,
			     sizeof(proc_command_line_sanitized),
			     "androidboot.flash.locked=",
			     "androidboot.flash.locked=1");
	cmdline_ensure_token(proc_command_line_sanitized,
			     sizeof(proc_command_line_sanitized),
			     "androidboot.vbmeta.device_state=",
			     "androidboot.vbmeta.device_state=locked");
	cmdline_ensure_token(proc_command_line_sanitized,
			     sizeof(proc_command_line_sanitized),
			     "androidboot.veritymode=",
			     "androidboot.veritymode=enforcing");
	cmdline_replace_token(proc_command_line, sizeof(proc_command_line),
			      "androidboot.vbmeta.digest= ",
			      "androidboot.vbmeta.digest=1376ab7eef4e0aa412854276492aa0c62fc02b963bab18603ae8e1f3f10b7f32");
	cmdline_ensure_token(proc_command_line, sizeof(proc_command_line),
			     "androidboot.vbmeta.digest=",
			     "androidboot.vbmeta.digest=1376ab7eef4e0aa412854276492aa0c62fc02b963bab18603ae8e1f3f10b7f32");
}

#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
extern struct static_key_false susfs_is_fake_cmdline_or_bootconfig_buffer_set;
extern void susfs_spoof_cmdline_or_bootconfig(struct seq_file *m);
#endif

static int cmdline_proc_show(struct seq_file *m, void *v)
{
#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
	if (static_branch_likely(&susfs_is_fake_cmdline_or_bootconfig_buffer_set)) {
		susfs_spoof_cmdline_or_bootconfig(m);
		seq_putc(m, '\n');
		return 0;
	}
#endif
	seq_printf(m, "%s\n",
		   cmdline_sanitize_enabled() ? proc_command_line_sanitized :
						proc_command_line);
	return 0;
}

static int cmdline_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, cmdline_proc_show, NULL);
}

static const struct file_operations cmdline_proc_fops = {
	.open		= cmdline_proc_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.release	= single_release,
};

static int __init proc_cmdline_init(void)
{
	proc_command_line_init();

	proc_create("cmdline", 0, NULL, &cmdline_proc_fops);
	return 0;
}
fs_initcall(proc_cmdline_init);
