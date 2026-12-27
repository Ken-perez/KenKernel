#ifndef _LINUX_KENKERNEL_H
#define _LINUX_KENKERNEL_H

#include <linux/types.h>
#include <linux/errno.h>

#define KENKERNEL_VERSION "1.0.0"

enum kenkernel_wifi_profile {
	KENKERNEL_WIFI_BALANCED = 0,
	KENKERNEL_WIFI_POWERSAVE,
	KENKERNEL_WIFI_PERFORMANCE,
	KENKERNEL_WIFI_PROFILE_COUNT,
};

#if defined(CONFIG_SECURITY_SELINUX) && defined(CONFIG_SECURITY_SELINUX_DEVELOP)
int kenkernel_selinux_get_enforcing(void);
int kenkernel_selinux_set_enforcing(int value);
#else
static inline int kenkernel_selinux_get_enforcing(void)
{
	return 0;
}

static inline int kenkernel_selinux_set_enforcing(int value)
{
	return -EOPNOTSUPP;
}
#endif

#ifdef CONFIG_CFG80211
int kenkernel_wifi_get_profile(void);
int kenkernel_wifi_set_profile(int profile);
int kenkernel_wifi_profile_from_name(const char *name);
const char *kenkernel_wifi_profile_name(int profile);
#else
static inline int kenkernel_wifi_get_profile(void)
{
	return 0;
}

static inline int kenkernel_wifi_set_profile(int profile)
{
	return -EOPNOTSUPP;
}

static inline int kenkernel_wifi_profile_from_name(const char *name)
{
	return -EOPNOTSUPP;
}

static inline const char *kenkernel_wifi_profile_name(int profile)
{
	return "unavailable";
}
#endif

#endif /* _LINUX_KENKERNEL_H */
