/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Reflex CPUFreq governor: the only kernel-version differences.
 * cpufreq_reflex.c is byte-identical across versions; this file is not.
 *
 * Linux 4.14:
 * - cpufreq_driver_adjust_perf() takes policy->cpu and no max_perf.
 * - map_util_perf() was renamed/moved to sugov_apply_dvfs_headroom() in
 *   cpufreq_schedutil.c (commit f4b09768a6e3), so provide map_util_perf()
 *   locally for reflex.
 */
#ifndef _CPUFREQ_REFLEX_COMPAT_H
#define _CPUFREQ_REFLEX_COMPAT_H

static inline unsigned long map_util_perf(unsigned long util)
{
	return util + (util >> 2);
}

static inline void rfx_adjust_perf(struct cpufreq_policy *policy,
				   unsigned long min_perf,
				   unsigned long target_perf,
				   unsigned long max_perf,
				   unsigned long capacity)
{
	cpufreq_driver_adjust_perf(policy->cpu, min_perf, target_perf, capacity);
}

#endif /* _CPUFREQ_REFLEX_COMPAT_H */
