/**
 *  Copyright 2026 Univ. Grenoble Alpes, Inria, TIMA Laboratory
 *
 *  SPDX-License-Identifier: Apache-2.0 WITH SHL-2.1
 */
#ifndef __HPDCACHE_TEST_CONFIG_H__
#define __HPDCACHE_TEST_CONFIG_H__

#include <cstdint>
#include <ostream>

struct hpdcache_test_runtime_config
{
    bool enable = true;
    uint8_t wbuf_threshold = 1;
    bool wbuf_reset_timecnt_on_write = true;
    bool wbuf_sequential_waw = false;
    bool wbuf_inhibit_write_coalescing = false;
    bool prefetch_updt_plru = false;
    bool error_on_cacheable_amo = false;
    bool rtab_single_entry = false;
    bool default_wb = false;
    bool scrub_enable = true;
    uint8_t scrub_period = 14;
    bool scrub_restart = true;
};

inline std::ostream &operator<<(std::ostream &os, const hpdcache_test_runtime_config &config)
{
    return os << "enable=" << config.enable
              << " wbuf_threshold=" << static_cast<unsigned>(config.wbuf_threshold)
              << " scrub_enable=" << config.scrub_enable
              << " scrub_period=" << static_cast<unsigned>(config.scrub_period);
}

#endif // __HPDCACHE_TEST_CONFIG_H__
