/**
 *  SPDX-License-Identifier: Apache-2.0 WITH SHL-2.1
 */
#ifndef __HPDCACHE_TEST_MEM_RESP_DELAY_PROFILE_H__
#define __HPDCACHE_TEST_MEM_RESP_DELAY_PROFILE_H__

#include "hpdcache_test_range_distribution.h"

template <class rand_gen>
static hpdcache_test_range_distribution<int, rand_gen> hpdcache_fixed_delay(int delay)
{
    hpdcache_test_range_distribution<int, rand_gen> result;
    result.add_value_weight(delay, delay, 1);
    return result;
}

template <class rand_gen> class hpdcache_test_mem_resp_delay_profile
{
  public:
    using delay_distribution_t = hpdcache_test_range_distribution<int, rand_gen>;

    virtual ~hpdcache_test_mem_resp_delay_profile() = default;

    delay_distribution_t read_address;
    delay_distribution_t read_data;
    delay_distribution_t write_address;
    delay_distribution_t write_data;
    delay_distribution_t write_acknowledgement;
};

template <class rand_gen>
class hpdcache_test_fixed_delay_profile : public hpdcache_test_mem_resp_delay_profile<rand_gen>
{
    using base_t = hpdcache_test_mem_resp_delay_profile<rand_gen>;

  public:
    hpdcache_test_fixed_delay_profile(int read_address_delay, int read_data_delay,
                                      int write_address_delay, int write_data_delay,
                                      int write_acknowledgement_delay)
    {
        this->read_address = hpdcache_fixed_delay<rand_gen>(read_address_delay);
        this->read_data = hpdcache_fixed_delay<rand_gen>(read_data_delay);
        this->write_address = hpdcache_fixed_delay<rand_gen>(write_address_delay);
        this->write_data = hpdcache_fixed_delay<rand_gen>(write_data_delay);
        this->write_acknowledgement = hpdcache_fixed_delay<rand_gen>(write_acknowledgement_delay);
    }
};

template <class rand_gen>
class hpdcache_test_weighted_range_delay_profile
    : public hpdcache_test_mem_resp_delay_profile<rand_gen>
{
  public:
    hpdcache_test_weighted_range_delay_profile()
    {
        this->read_address.add_value_weight(0, 2, 90);
        this->read_address.add_value_weight(3, 8, 8);
        this->read_address.add_value_weight(9, 32, 2);

        this->read_data.add_value_weight(0, 2, 8);
        this->read_data.add_value_weight(3, 8, 90);
        this->read_data.add_value_weight(9, 64, 2);

        this->write_address.add_value_weight(0, 2, 90);
        this->write_address.add_value_weight(3, 8, 8);
        this->write_address.add_value_weight(9, 32, 2);

        this->write_data.add_value_weight(0, 2, 90);
        this->write_data.add_value_weight(3, 8, 8);
        this->write_data.add_value_weight(9, 32, 2);

        this->write_acknowledgement.add_value_weight(0, 2, 8);
        this->write_acknowledgement.add_value_weight(3, 8, 90);
        this->write_acknowledgement.add_value_weight(9, 64, 2);
    }
};

template <class rand_gen>
class hpdcache_test_read_delay_profile : public hpdcache_test_fixed_delay_profile<rand_gen>
{
  public:
    hpdcache_test_read_delay_profile() : hpdcache_test_fixed_delay_profile<rand_gen>(0, 0, 0, 0, 0)
    {
    }
};

template <class rand_gen>
class hpdcache_test_write_delay_profile : public hpdcache_test_fixed_delay_profile<rand_gen>
{
  public:
    hpdcache_test_write_delay_profile()
        : hpdcache_test_fixed_delay_profile<rand_gen>(0, 16, 0, 0, 0)
    {
    }
};

template <class rand_gen>
class hpdcache_test_ecc_rtab_delay_profile
    : public hpdcache_test_weighted_range_delay_profile<rand_gen>
{
  public:
    hpdcache_test_ecc_rtab_delay_profile()
    {
        this->read_address = hpdcache_fixed_delay<rand_gen>(0);
        this->read_data = hpdcache_fixed_delay<rand_gen>(100);
    }
};

template <class rand_gen>
class hpdcache_test_wbuf_threshold_delay_profile
    : public hpdcache_test_weighted_range_delay_profile<rand_gen>
{
  public:
    hpdcache_test_wbuf_threshold_delay_profile()
    {
        this->write_address = hpdcache_fixed_delay<rand_gen>(0);
        this->write_data = hpdcache_fixed_delay<rand_gen>(0);
        this->write_acknowledgement = hpdcache_fixed_delay<rand_gen>(0);
    }
};

#endif // __HPDCACHE_TEST_MEM_RESP_DELAY_PROFILE_H__
