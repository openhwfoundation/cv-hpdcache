/**
 *  Copyright 2026 Univ. Grenoble Alpes, Inria, TIMA Laboratory
 *
 *  SPDX-License-Identifier: Apache-2.0 WITH SHL-2.1
 */
#ifndef __HPDCACHE_TEST_CONFIG_DRIVER_H__
#define __HPDCACHE_TEST_CONFIG_DRIVER_H__

#include <systemc>

#include "hpdcache_test_config.h"

class hpdcache_test_config_driver : public sc_core::sc_module
{
  public:
    sc_core::sc_in<bool> clk_i;
    sc_core::sc_fifo_in<hpdcache_test_runtime_config> config_i;
    sc_core::sc_fifo_out<uint64_t> config_applied_o;

    sc_core::sc_out<bool> cfg_enable_o;
    sc_core::sc_out<sc_dt::sc_bv<3>> cfg_wbuf_threshold_o;
    sc_core::sc_out<bool> cfg_wbuf_reset_timecnt_on_write_o;
    sc_core::sc_out<bool> cfg_wbuf_sequential_waw_o;
    sc_core::sc_out<bool> cfg_wbuf_inhibit_write_coalescing_o;
    sc_core::sc_out<bool> cfg_prefetch_updt_plru_o;
    sc_core::sc_out<bool> cfg_error_on_cacheable_amo_o;
    sc_core::sc_out<bool> cfg_rtab_single_entry_o;
    sc_core::sc_out<bool> cfg_default_wb_o;
    sc_core::sc_out<bool> cfg_scrub_enable_o;
    sc_core::sc_out<sc_dt::sc_bv<6>> cfg_scrub_period_o;
    sc_core::sc_out<bool> cfg_scrub_restart_o;

    hpdcache_test_config_driver(sc_core::sc_module_name nm)
        : sc_core::sc_module(nm), clk_i("clk_i"), config_i("config_i"),
          config_applied_o("config_applied_o"), cfg_enable_o("cfg_enable_o"),
          cfg_wbuf_threshold_o("cfg_wbuf_threshold_o"),
          cfg_wbuf_reset_timecnt_on_write_o("cfg_wbuf_reset_timecnt_on_write_o"),
          cfg_wbuf_sequential_waw_o("cfg_wbuf_sequential_waw_o"),
          cfg_wbuf_inhibit_write_coalescing_o("cfg_wbuf_inhibit_write_coalescing_o"),
          cfg_prefetch_updt_plru_o("cfg_prefetch_updt_plru_o"),
          cfg_error_on_cacheable_amo_o("cfg_error_on_cacheable_amo_o"),
          cfg_rtab_single_entry_o("cfg_rtab_single_entry_o"), cfg_default_wb_o("cfg_default_wb_o"),
          cfg_scrub_enable_o("cfg_scrub_enable_o"), cfg_scrub_period_o("cfg_scrub_period_o"),
          cfg_scrub_restart_o("cfg_scrub_restart_o")
    {
        SC_THREAD(run);
        sensitive << clk_i.pos();
    }

  private:
#if SC_VERSION_MAJOR < 3
    SC_HAS_PROCESS(hpdcache_test_config_driver);
#endif

    static void drive(const hpdcache_test_runtime_config &config, sc_core::sc_out<bool> &cfg_enable,
                      sc_core::sc_out<sc_dt::sc_bv<3>> &cfg_wbuf_threshold,
                      sc_core::sc_out<bool> &cfg_wbuf_reset_timecnt_on_write,
                      sc_core::sc_out<bool> &cfg_wbuf_sequential_waw,
                      sc_core::sc_out<bool> &cfg_wbuf_inhibit_write_coalescing,
                      sc_core::sc_out<bool> &cfg_prefetch_updt_plru,
                      sc_core::sc_out<bool> &cfg_error_on_cacheable_amo,
                      sc_core::sc_out<bool> &cfg_rtab_single_entry,
                      sc_core::sc_out<bool> &cfg_default_wb,
                      sc_core::sc_out<bool> &cfg_scrub_enable,
                      sc_core::sc_out<sc_dt::sc_bv<6>> &cfg_scrub_period,
                      sc_core::sc_out<bool> &cfg_scrub_restart)
    {
        cfg_enable.write(config.enable);
        cfg_wbuf_threshold.write(config.wbuf_threshold);
        cfg_wbuf_reset_timecnt_on_write.write(config.wbuf_reset_timecnt_on_write);
        cfg_wbuf_sequential_waw.write(config.wbuf_sequential_waw);
        cfg_wbuf_inhibit_write_coalescing.write(config.wbuf_inhibit_write_coalescing);
        cfg_prefetch_updt_plru.write(config.prefetch_updt_plru);
        cfg_error_on_cacheable_amo.write(config.error_on_cacheable_amo);
        cfg_rtab_single_entry.write(config.rtab_single_entry);
        cfg_default_wb.write(config.default_wb);
        cfg_scrub_enable.write(config.scrub_enable);
        cfg_scrub_period.write(config.scrub_period);
        cfg_scrub_restart.write(config.scrub_restart);
    }

    void run()
    {
        hpdcache_test_runtime_config config;
        drive(config, cfg_enable_o, cfg_wbuf_threshold_o, cfg_wbuf_reset_timecnt_on_write_o,
              cfg_wbuf_sequential_waw_o, cfg_wbuf_inhibit_write_coalescing_o,
              cfg_prefetch_updt_plru_o, cfg_error_on_cacheable_amo_o, cfg_rtab_single_entry_o,
              cfg_default_wb_o, cfg_scrub_enable_o, cfg_scrub_period_o, cfg_scrub_restart_o);

        for (;;) {
            config_i.read(config);
            wait();
            drive(config, cfg_enable_o, cfg_wbuf_threshold_o, cfg_wbuf_reset_timecnt_on_write_o,
                  cfg_wbuf_sequential_waw_o, cfg_wbuf_inhibit_write_coalescing_o,
                  cfg_prefetch_updt_plru_o, cfg_error_on_cacheable_amo_o, cfg_rtab_single_entry_o,
                  cfg_default_wb_o, cfg_scrub_enable_o, cfg_scrub_period_o, cfg_scrub_restart_o);
            config_applied_o.write(1);
        }
    }
};

#endif // __HPDCACHE_TEST_CONFIG_DRIVER_H__
