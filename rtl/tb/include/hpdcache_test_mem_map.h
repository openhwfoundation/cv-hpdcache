/**
 *  Copyright 2026 Univ. Grenoble Alpes, Inria, TIMA Laboratory
 *
 *  SPDX-License-Identifier: Apache-2.0 WITH SHL-2.1
 */
/**
 *  Description: Shared memory map for the HPDCACHE testbench
 */
#ifndef __HPDCACHE_TEST_MEM_MAP_H__
#define __HPDCACHE_TEST_MEM_MAP_H__

#include <cstdint>
#include <vector>

#include "hpdcache_test_defs.h"

class hpdcache_test_mem_map
{
  public:
    enum wr_policy_e
    {
        WR_POLICY_AUTO = 0,
        WR_POLICY_WB = 1,
        WR_POLICY_WT = 2,
        WR_POLICY_RANDOM = 3
    };

    struct segment_t
    {
        uint64_t base_addr;
        uint64_t length;
        bool uncached;
        bool amo_supported;
        wr_policy_e wr_policy_hint;
        bool error;

        segment_t(uint64_t base, uint64_t length, bool uncached, bool amo_supported,
                  wr_policy_e wr_policy_hint, bool error)
            : base_addr(base), length(length), uncached(uncached), amo_supported(amo_supported),
              wr_policy_hint(wr_policy_hint), error(error)
        {
        }

        uint64_t get_base() const { return base_addr; }
        uint64_t get_length() const { return length; }
        uint64_t get_end() const { return base_addr + length - 1ULL; }
        bool is_uncached() const { return uncached; }
        bool is_amo_supported() const { return amo_supported; }
        wr_policy_e get_wr_policy_hint() const { return wr_policy_hint; }
    };

    void add_segment(uint64_t base, uint64_t length, bool uncached, bool amo_supported,
                     wr_policy_e wr_policy_hint, bool error)
    {
        segments.emplace_back(base, length, uncached, amo_supported, wr_policy_hint, error);
    }

    const segment_t &get_segment(size_t index) const { return segments.at(index); }

    size_t size() const { return segments.size(); }

    static bool within_region(uint64_t base0, uint64_t end0, uint64_t base1, uint64_t end1)
    {
        if (end0 <= base1)
            return false;
        if (base0 >= end1)
            return false;
        return true;
    }

    bool within_error_region(uint64_t base, uint64_t end) const
    {
        for (const segment_t &segment : segments) {
            if (segment.error &&
                within_region(segment.get_base(), segment.get_base() + segment.get_length(), base,
                              end))
                return segment.error;
        }
        return false;
    }

  private:
    std::vector<segment_t> segments;
};

#endif /* __HPDCACHE_TEST_MEM_MAP_H__ */
