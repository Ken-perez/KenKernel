/*
 * KenKernel live controls
 *
 * Exposes sysfs entries under /sys/kernel/kenkernel:
 *   version      - KenKernel release version (read-only)
 *   release      - kernel UTS release string (read-only)
 *   selinux_mode - switch SELinux between enforcing and permissive live
 *   wifi_profile - select the cfg80211 Wi-Fi power management profile
 */

#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/string.h>
#include <linux/kenkernel.h>
#include <linux/module.h>
#include <generated/utsrelease.h>

static struct kobject *kenkernel_kobj;

static char *kenkernel_trim(char *s)
{
	char *end;

	while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r')
		s++;
	end = s + strlen(s);
	while (end > s && (end[-1] == ' ' || end[-1] == '\t' ||
			   end[-1] == '\n' || end[-1] == '\r'))
		*--end = '\0';
	return s;
}

static void kenkernel_tolower(char *s)
{
	for (; *s; s++) {
		if (*s >= 'A' && *s <= 'Z')
			*s = *s - 'A' + 'a';
	}
}

static ssize_t kenkernel_version_show(struct kobject *kobj,
				      struct kobj_attribute *attr, char *buf)
{
	return scnprintf(buf, PAGE_SIZE, "%s\n", KENKERNEL_VERSION);
}

static ssize_t kenkernel_release_show(struct kobject *kobj,
				      struct kobj_attribute *attr, char *buf)
{
	return scnprintf(buf, PAGE_SIZE, "%s\n", UTS_RELEASE);
}

static ssize_t kenkernel_selinux_mode_show(struct kobject *kobj,
					   struct kobj_attribute *attr,
					   char *buf)
{
#if defined(CONFIG_SECURITY_SELINUX) && defined(CONFIG_SECURITY_SELINUX_DEVELOP)
	return scnprintf(buf, PAGE_SIZE, "%s\n",
			 kenkernel_selinux_get_enforcing() ?
			 "enforcing" : "permissive");
#else
	return scnprintf(buf, PAGE_SIZE, "unsupported\n");
#endif
}

static ssize_t kenkernel_selinux_mode_store(struct kobject *kobj,
					    struct kobj_attribute *attr,
					    const char *page, size_t count)
{
#if defined(CONFIG_SECURITY_SELINUX) && defined(CONFIG_SECURITY_SELINUX_DEVELOP)
	char buf[32];
	char *arg;
	int value, err;

	if (count == 0 || count >= sizeof(buf))
		return -EINVAL;
	memcpy(buf, page, count);
	buf[count] = '\0';

	arg = kenkernel_trim(buf);
	kenkernel_tolower(arg);

	if (!strcmp(arg, "1") || !strcmp(arg, "enforcing") ||
	    !strcmp(arg, "enforce")) {
		value = 1;
	} else if (!strcmp(arg, "0") || !strcmp(arg, "permissive") ||
		   !strcmp(arg, "permit")) {
		value = 0;
	} else if (!strcmp(arg, "toggle")) {
		value = !kenkernel_selinux_get_enforcing();
	} else {
		return -EINVAL;
	}

	err = kenkernel_selinux_set_enforcing(value);
	if (err)
		return err;

	pr_info("kenkernel: SELinux mode set to %s\n",
		value ? "enforcing" : "permissive");
	return count;
#else
	return -EOPNOTSUPP;
#endif
}

static ssize_t kenkernel_wifi_profile_show(struct kobject *kobj,
					   struct kobj_attribute *attr,
					   char *buf)
{
#ifdef CONFIG_CFG80211
	return scnprintf(buf, PAGE_SIZE, "%s\n",
			 kenkernel_wifi_profile_name(
				 kenkernel_wifi_get_profile()));
#else
	return scnprintf(buf, PAGE_SIZE, "unavailable\n");
#endif
}

static ssize_t kenkernel_wifi_profile_store(struct kobject *kobj,
					    struct kobj_attribute *attr,
					    const char *page, size_t count)
{
#ifdef CONFIG_CFG80211
	char buf[32];
	char *arg;
	int profile, err;

	if (count == 0 || count >= sizeof(buf))
		return -EINVAL;
	memcpy(buf, page, count);
	buf[count] = '\0';

	arg = kenkernel_trim(buf);
	kenkernel_tolower(arg);

	profile = kenkernel_wifi_profile_from_name(arg);
	if (profile < 0)
		return profile;

	err = kenkernel_wifi_set_profile(profile);
	if (err)
		return err;

	pr_info("kenkernel: Wi-Fi profile set to %s\n",
		kenkernel_wifi_profile_name(profile));
	return count;
#else
	return -EOPNOTSUPP;
#endif
}

static struct kobj_attribute kenkernel_version_attr =
	__ATTR(version, 0444, kenkernel_version_show, NULL);
static struct kobj_attribute kenkernel_release_attr =
	__ATTR(release, 0444, kenkernel_release_show, NULL);
static struct kobj_attribute kenkernel_selinux_mode_attr =
	__ATTR(selinux_mode, 0644, kenkernel_selinux_mode_show,
	       kenkernel_selinux_mode_store);
static struct kobj_attribute kenkernel_wifi_profile_attr =
	__ATTR(wifi_profile, 0644, kenkernel_wifi_profile_show,
	       kenkernel_wifi_profile_store);

static int __init kenkernel_live_init(void)
{
	int err;

	kenkernel_kobj = kobject_create_and_add("kenkernel", kernel_kobj);
	if (!kenkernel_kobj)
		return -ENOMEM;

	err = sysfs_create_file(kenkernel_kobj,
				&kenkernel_version_attr.attr);
	if (err)
		goto err_version;

	err = sysfs_create_file(kenkernel_kobj,
				&kenkernel_release_attr.attr);
	if (err)
		goto err_release;

	err = sysfs_create_file(kenkernel_kobj,
				&kenkernel_selinux_mode_attr.attr);
	if (err)
		goto err_selinux;

	err = sysfs_create_file(kenkernel_kobj,
				&kenkernel_wifi_profile_attr.attr);
	if (err)
		goto err_wifi;

	pr_info("KenKernel live controls ready at /sys/kernel/kenkernel\n");
	return 0;

err_wifi:
	sysfs_remove_file(kenkernel_kobj,
			  &kenkernel_selinux_mode_attr.attr);
err_selinux:
	sysfs_remove_file(kenkernel_kobj,
			  &kenkernel_release_attr.attr);
err_release:
	sysfs_remove_file(kenkernel_kobj,
			  &kenkernel_version_attr.attr);
err_version:
	kobject_put(kenkernel_kobj);
	return err;
}

late_initcall(kenkernel_live_init);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("KenKernel live controls");
