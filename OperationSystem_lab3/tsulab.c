#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/time.h>
#include <linux/timekeeping.h>
#include <linux/version.h>

static struct proc_dir_entry *proc_file;

static ssize_t procfile_read(struct file *file, char __user *buffer, size_t buffer_length, loff_t *offset) {
    char message[128];
    size_t length;
    struct timespec64 ts;
    struct tm tm;
    time64_t next_new_year, seconds_left;

    if (*offset != 0) return 0;

    ktime_get_real_ts64(&ts);
    time64_to_tm(ts.tv_sec, 0, &tm);
    
    unsigned int next_year = tm.tm_year + 1900 + 1;
    next_new_year = mktime64(next_year, 1, 1, 0, 0, 0);
    seconds_left = next_new_year - ts.tv_sec;

    length = snprintf(message, sizeof(message), "Seconds until New Year: %lld\n", seconds_left);
    
    if (length > buffer_length) length = buffer_length;
    if (copy_to_user(buffer, message, length)) return -EFAULT;

    *offset += length;
    return length;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops proc_file_ops = {
    .proc_read = procfile_read,
};
#else
static const struct file_operations proc_file_ops = {
    .read = procfile_read,
};
#endif

static int __init tsulab_init(void) {
    pr_info("Welcome to the Tomsk State University\n");
    proc_file = proc_create("tsulab", 0644, NULL, &proc_file_ops);
    if (!proc_file) return -ENOMEM;
    return 0;
}

static void __exit tsulab_exit(void) {
    proc_remove(proc_file);
    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);
MODULE_LICENSE("GPL");