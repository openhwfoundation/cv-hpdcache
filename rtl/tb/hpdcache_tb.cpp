/**
 *  Copyright 2023,2024 Commissariat a l'Energie Atomique et aux Energies Alternatives (CEA)
 *  Copyright 2025 Inria, Universite Grenoble-Alpes, TIMA
 *
 *  SPDX-License-Identifier: Apache-2.0 WITH SHL-2.1
 */
/**
 *  Author     : Cesar Fuguet
 *  Date       : October, 2024
 *  Description: Definition of the entry point for the HPDCACHE testbench
 */
#include <getopt.h>
#include <verilated.h>

#include <array>
#include <chrono>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <systemc>
#if VM_TRACE
#include <verilated_vcd_sc.h>
#endif

#include "Vhpdcache_wrapper.h"
#include "hpdcache_test_agent.h"
#include "hpdcache_test_config_driver.h"
#include "hpdcache_test_defs.h"
#include "hpdcache_test_mem_resp_delay_profile.h"
#include "hpdcache_test_mem_resp_model.h"
#include "hpdcache_test_scoreboard.h"
#include "hpdcache_test_sequence.h"
#include "logger.h"
#include "sequence_lib/hpdcache_test_ecc_rtab_seq.h"
#include "sequence_lib/hpdcache_test_from_trace_seq.h"
#include "sequence_lib/hpdcache_test_random_seq.h"
#include "sequence_lib/hpdcache_test_read_seq.h"
#include "sequence_lib/hpdcache_test_unique_set_seq.h"
#include "sequence_lib/hpdcache_test_wbuf_threshold_seq.h"
#include "sequence_lib/hpdcache_test_write_seq.h"

class hpdcache_test_env
{
  public:
    uint64_t max_cycles;
    uint64_t max_trans;
    size_t error_limit;
    bool trace_on;
    std::string trace_name;
    std::string file_name;
    std::string sequence_name;
    std::string mem_delay_profile;
    int mem_read_address_delay = 0;
    int mem_read_data_delay = 0;
    int mem_write_address_delay = 0;
    int mem_write_data_delay = 0;
    int mem_write_ack_delay = 0;

  private:
    using rand_gen_t = std::default_random_engine;
    using mem_resp_t = hpdcache_test_mem_resp_model<rand_gen_t>;
    using mem_map_t = hpdcache_test_mem_map;
    using sequence_t = hpdcache_test_sequence<rand_gen_t>;
    using scoreboard_t = hpdcache_test_scoreboard<rand_gen_t>;
    std::string covname;
    std::shared_ptr<VerilatedVcdSc> tf;
    std::shared_ptr<sequence_t> seq;

  public:
    hpdcache_test_env()
        : max_cycles(1ULL << 30), max_trans(100), error_limit(0), covname(""), tf(nullptr),
          seq(nullptr)
    {
        top = std::make_shared<Vhpdcache_wrapper>("i_top");
        hpdcache_test_agent_i = std::make_shared<hpdcache_test_agent>("i_agent");
        hpdcache_test_config_driver_i =
            std::make_shared<hpdcache_test_config_driver>("i_config_driver");
        memory_map_i = std::make_shared<mem_map_t>();
        hpdcache_test_mem_resp_model_i = std::make_shared<mem_resp_t>("i_mem", memory_map_i);
        hpdcache_test_scoreboard_i = std::make_shared<scoreboard_t>("i_scoreboard");
    }

    void build()
    {
        std::cout << "Building the testbench..." << std::endl;

        if (random_seed == 0) {
            this->set_random_seed(std::chrono::system_clock::now().time_since_epoch().count());
        }
        std::cout << "info: setting random seed to " << random_seed << std::endl;

        top->clk_i(clk_i);
        top->rst_ni(rst_ni);
        top->wbuf_flush_i(wbuf_flush);
        top->core_req_valid_i(core_req_valid);
        top->core_req_ready_o(core_req_ready);
        top->core_req_i(core_req);
        top->core_req_abort_i(core_req_abort);
        top->core_req_tag_i(core_req_tag);
        top->core_req_pma_i(core_req_pma);
        top->core_rsp_valid_o(core_rsp_valid);
        top->core_rsp_o(core_rsp);
        top->mem_req_read_ready_i(mem_req_read_ready);
        top->mem_req_read_valid_o(mem_req_read_valid);
        top->mem_req_read_addr_o(mem_req_read_addr);
        top->mem_req_read_len_o(mem_req_read_len);
        top->mem_req_read_size_o(mem_req_read_size);
        top->mem_req_read_id_o(mem_req_read_id);
        top->mem_req_read_command_o(mem_req_read_command);
        top->mem_req_read_atomic_o(mem_req_read_atomic);
        top->mem_req_read_cacheable_o(mem_req_read_cacheable);
        top->mem_resp_read_ready_o(mem_resp_read_ready);
        top->mem_resp_read_valid_i(mem_resp_read_valid);
        top->mem_resp_read_error_i(mem_resp_read_error);
        top->mem_resp_read_id_i(mem_resp_read_id);
        top->mem_resp_read_data_i(mem_resp_read_data);
        top->mem_resp_read_last_i(mem_resp_read_last);
        top->mem_req_write_ready_i(mem_req_write_ready);
        top->mem_req_write_valid_o(mem_req_write_valid);
        top->mem_req_write_addr_o(mem_req_write_addr);
        top->mem_req_write_len_o(mem_req_write_len);
        top->mem_req_write_size_o(mem_req_write_size);
        top->mem_req_write_id_o(mem_req_write_id);
        top->mem_req_write_command_o(mem_req_write_command);
        top->mem_req_write_atomic_o(mem_req_write_atomic);
        top->mem_req_write_cacheable_o(mem_req_write_cacheable);
        top->mem_req_write_data_ready_i(mem_req_write_data_ready);
        top->mem_req_write_data_valid_o(mem_req_write_data_valid);
        top->mem_req_write_data_o(mem_req_write_data);
        top->mem_req_write_be_o(mem_req_write_be);
        top->mem_req_write_last_o(mem_req_write_last);
        top->mem_resp_write_ready_o(mem_resp_write_ready);
        top->mem_resp_write_valid_i(mem_resp_write_valid);
        top->mem_resp_write_is_atomic_i(mem_resp_write_is_atomic);
        top->mem_resp_write_error_i(mem_resp_write_error);
        top->mem_resp_write_id_i(mem_resp_write_id);
        top->evt_cache_write_miss_o(evt_cache_write_miss);
        top->evt_cache_read_miss_o(evt_cache_read_miss);
        top->evt_cache_dir_unc_err_o(evt_cache_dir_unc_err);
        top->evt_cache_dir_cor_err_o(evt_cache_dir_cor_err);
        top->evt_cache_dat_unc_err_o(evt_cache_dat_unc_err);
        top->evt_cache_dat_cor_err_o(evt_cache_dat_cor_err);
        top->evt_scrub_complete_o(evt_scrub_complete);
        top->evt_uncached_req_o(evt_uncached_req);
        top->evt_cmo_req_o(evt_cmo_req);
        top->evt_write_req_o(evt_write_req);
        top->evt_read_req_o(evt_read_req);
        top->evt_prefetch_req_o(evt_prefetch_req);
        top->evt_req_on_hold_o(evt_req_on_hold);
        top->evt_rtab_rollback_o(evt_rtab_rollback);
        top->evt_stall_refill_o(evt_stall_refill);
        top->evt_stall_o(evt_stall);
        top->wbuf_empty_o(wbuf_empty);
        top->cfg_enable_i(cfg_enable);
        top->cfg_wbuf_threshold_i(cfg_wbuf_threshold);
        top->cfg_wbuf_reset_timecnt_on_write_i(cfg_wbuf_reset_timecnt_on_write);
        top->cfg_wbuf_sequential_waw_i(cfg_wbuf_sequential_waw);
        top->cfg_wbuf_inhibit_write_coalescing_i(cfg_wbuf_inhibit_write_coalescing);
        top->cfg_prefetch_updt_plru_i(cfg_prefetch_updt_plru);
        top->cfg_error_on_cacheable_amo_i(cfg_error_on_cacheable_amo);
        top->cfg_rtab_single_entry_i(cfg_rtab_single_entry);
        top->cfg_default_wb_i(cfg_default_wb);
        top->cfg_scrub_enable_i(cfg_scrub_enable);
        top->cfg_scrub_period_i(cfg_scrub_period);
        top->cfg_scrub_restart_i(cfg_scrub_restart);

        hpdcache_test_config_driver_i->clk_i(clk_i);
        hpdcache_test_config_driver_i->config_i(config_update_fifo);
        hpdcache_test_config_driver_i->config_applied_o(config_applied_fifo);
        hpdcache_test_config_driver_i->cfg_enable_o(cfg_enable);
        hpdcache_test_config_driver_i->cfg_wbuf_threshold_o(cfg_wbuf_threshold);
        hpdcache_test_config_driver_i->cfg_wbuf_reset_timecnt_on_write_o(
            cfg_wbuf_reset_timecnt_on_write);
        hpdcache_test_config_driver_i->cfg_wbuf_sequential_waw_o(cfg_wbuf_sequential_waw);
        hpdcache_test_config_driver_i->cfg_wbuf_inhibit_write_coalescing_o(
            cfg_wbuf_inhibit_write_coalescing);
        hpdcache_test_config_driver_i->cfg_prefetch_updt_plru_o(cfg_prefetch_updt_plru);
        hpdcache_test_config_driver_i->cfg_error_on_cacheable_amo_o(cfg_error_on_cacheable_amo);
        hpdcache_test_config_driver_i->cfg_rtab_single_entry_o(cfg_rtab_single_entry);
        hpdcache_test_config_driver_i->cfg_default_wb_o(cfg_default_wb);
        hpdcache_test_config_driver_i->cfg_scrub_enable_o(cfg_scrub_enable);
        hpdcache_test_config_driver_i->cfg_scrub_period_o(cfg_scrub_period);
        hpdcache_test_config_driver_i->cfg_scrub_restart_o(cfg_scrub_restart);

        hpdcache_test_agent_i->clk_i(clk_i);
        hpdcache_test_agent_i->rst_ni(rst_ni);
        hpdcache_test_agent_i->core_req_valid_o(core_req_valid);
        hpdcache_test_agent_i->core_req_ready_i(core_req_ready);
        hpdcache_test_agent_i->core_req_o(core_req);
        hpdcache_test_agent_i->core_req_tag_o(core_req_tag);
        hpdcache_test_agent_i->core_req_pma_o(core_req_pma);
        hpdcache_test_agent_i->core_req_abort_o(core_req_abort);
        hpdcache_test_agent_i->core_rsp_valid_i(core_rsp_valid);
        hpdcache_test_agent_i->core_rsp_i(core_rsp);
        hpdcache_test_agent_i->sb_core_req_o(sb_core_req);
        hpdcache_test_agent_i->sb_core_resp_o(sb_core_resp);
        hpdcache_test_agent_i->no_inflight_requests_i(no_inflight_requests);

        hpdcache_test_mem_resp_model_i->clk_i(clk_i);
        hpdcache_test_mem_resp_model_i->rst_ni(rst_ni);
        hpdcache_test_mem_resp_model_i->mem_req_read_ready_o(mem_req_read_ready);
        hpdcache_test_mem_resp_model_i->mem_req_read_valid_i(mem_req_read_valid);
        hpdcache_test_mem_resp_model_i->mem_req_read_addr_i(mem_req_read_addr);
        hpdcache_test_mem_resp_model_i->mem_req_read_len_i(mem_req_read_len);
        hpdcache_test_mem_resp_model_i->mem_req_read_size_i(mem_req_read_size);
        hpdcache_test_mem_resp_model_i->mem_req_read_id_i(mem_req_read_id);
        hpdcache_test_mem_resp_model_i->mem_req_read_command_i(mem_req_read_command);
        hpdcache_test_mem_resp_model_i->mem_req_read_atomic_i(mem_req_read_atomic);
        hpdcache_test_mem_resp_model_i->mem_req_read_cacheable_i(mem_req_read_cacheable);
        hpdcache_test_mem_resp_model_i->mem_resp_read_ready_i(mem_resp_read_ready);
        hpdcache_test_mem_resp_model_i->mem_resp_read_valid_o(mem_resp_read_valid);
        hpdcache_test_mem_resp_model_i->mem_resp_read_error_o(mem_resp_read_error);
        hpdcache_test_mem_resp_model_i->mem_resp_read_id_o(mem_resp_read_id);
        hpdcache_test_mem_resp_model_i->mem_resp_read_data_o(mem_resp_read_data);
        hpdcache_test_mem_resp_model_i->mem_resp_read_last_o(mem_resp_read_last);
        hpdcache_test_mem_resp_model_i->mem_req_write_ready_o(mem_req_write_ready);
        hpdcache_test_mem_resp_model_i->mem_req_write_valid_i(mem_req_write_valid);
        hpdcache_test_mem_resp_model_i->mem_req_write_addr_i(mem_req_write_addr);
        hpdcache_test_mem_resp_model_i->mem_req_write_len_i(mem_req_write_len);
        hpdcache_test_mem_resp_model_i->mem_req_write_size_i(mem_req_write_size);
        hpdcache_test_mem_resp_model_i->mem_req_write_id_i(mem_req_write_id);
        hpdcache_test_mem_resp_model_i->mem_req_write_command_i(mem_req_write_command);
        hpdcache_test_mem_resp_model_i->mem_req_write_atomic_i(mem_req_write_atomic);
        hpdcache_test_mem_resp_model_i->mem_req_write_cacheable_i(mem_req_write_cacheable);
        hpdcache_test_mem_resp_model_i->mem_req_write_data_ready_o(mem_req_write_data_ready);
        hpdcache_test_mem_resp_model_i->mem_req_write_data_valid_i(mem_req_write_data_valid);
        hpdcache_test_mem_resp_model_i->mem_req_write_data_i(mem_req_write_data);
        hpdcache_test_mem_resp_model_i->mem_req_write_be_i(mem_req_write_be);
        hpdcache_test_mem_resp_model_i->mem_req_write_last_i(mem_req_write_last);
        hpdcache_test_mem_resp_model_i->mem_resp_write_ready_i(mem_resp_write_ready);
        hpdcache_test_mem_resp_model_i->mem_resp_write_valid_o(mem_resp_write_valid);
        hpdcache_test_mem_resp_model_i->mem_resp_write_is_atomic_o(mem_resp_write_is_atomic);
        hpdcache_test_mem_resp_model_i->mem_resp_write_error_o(mem_resp_write_error);
        hpdcache_test_mem_resp_model_i->mem_resp_write_id_o(mem_resp_write_id);
        hpdcache_test_mem_resp_model_i->sb_mem_read_req_o(sb_mem_read_req);
        hpdcache_test_mem_resp_model_i->sb_mem_read_resp_o(sb_mem_read_resp);
        hpdcache_test_mem_resp_model_i->sb_mem_write_req_o(sb_mem_write_req);
        hpdcache_test_mem_resp_model_i->sb_mem_write_resp_o(sb_mem_write_resp);

        hpdcache_test_scoreboard_i->clk_i(clk_i);
        hpdcache_test_scoreboard_i->core_req_i(sb_core_req);
        hpdcache_test_scoreboard_i->core_resp_i(sb_core_resp);
        hpdcache_test_scoreboard_i->mem_read_req_i(sb_mem_read_req);
        hpdcache_test_scoreboard_i->mem_read_resp_i(sb_mem_read_resp);
        hpdcache_test_scoreboard_i->mem_write_req_i(sb_mem_write_req);
        hpdcache_test_scoreboard_i->mem_write_resp_i(sb_mem_write_resp);
        hpdcache_test_scoreboard_i->evt_cache_write_miss_i(evt_cache_write_miss);
        hpdcache_test_scoreboard_i->evt_cache_read_miss_i(evt_cache_read_miss);
        hpdcache_test_scoreboard_i->evt_cache_dir_unc_err_i(evt_cache_dir_unc_err);
        hpdcache_test_scoreboard_i->evt_cache_dir_cor_err_i(evt_cache_dir_cor_err);
        hpdcache_test_scoreboard_i->evt_cache_dat_unc_err_i(evt_cache_dat_unc_err);
        hpdcache_test_scoreboard_i->evt_cache_dat_cor_err_i(evt_cache_dat_cor_err);
        hpdcache_test_scoreboard_i->evt_scrub_complete_i(evt_scrub_complete);
        hpdcache_test_scoreboard_i->evt_uncached_req_i(evt_uncached_req);
        hpdcache_test_scoreboard_i->evt_cmo_req_i(evt_cmo_req);
        hpdcache_test_scoreboard_i->evt_write_req_i(evt_write_req);
        hpdcache_test_scoreboard_i->evt_read_req_i(evt_read_req);
        hpdcache_test_scoreboard_i->evt_prefetch_req_i(evt_prefetch_req);
        hpdcache_test_scoreboard_i->evt_req_on_hold_i(evt_req_on_hold);
        hpdcache_test_scoreboard_i->evt_rtab_rollback_i(evt_rtab_rollback);
        hpdcache_test_scoreboard_i->evt_stall_refill_i(evt_stall_refill);
        hpdcache_test_scoreboard_i->evt_stall_i(evt_stall);
        hpdcache_test_scoreboard_i->no_inflight_requests_o(no_inflight_requests);

        seq->set_random_seed(random_seed);
        seq->set_max_transactions(this->max_trans);
        seq->config_update_o(config_update_fifo);
        seq->config_applied_i(config_applied_fifo);
        memory_random_gen.seed(random_seed ^ 0x6d656d6f7279ULL);
        hpdcache_test_mem_resp_model_i->set_random_gen(&memory_random_gen);
        std::unique_ptr<hpdcache_test_mem_resp_delay_profile<rand_gen_t>> delay_profile;
        if (mem_delay_profile.empty()) {
            if (sequence_name == "read")
                delay_profile = std::make_unique<hpdcache_test_read_delay_profile<rand_gen_t>>();
            else if (sequence_name == "write")
                delay_profile = std::make_unique<hpdcache_test_write_delay_profile<rand_gen_t>>();
            else if (sequence_name == "ecc_rtab")
                delay_profile =
                    std::make_unique<hpdcache_test_ecc_rtab_delay_profile<rand_gen_t>>();
            else if (sequence_name == "wbuf_threshold")
                delay_profile =
                    std::make_unique<hpdcache_test_wbuf_threshold_delay_profile<rand_gen_t>>();
            else
                delay_profile =
                    std::make_unique<hpdcache_test_weighted_range_delay_profile<rand_gen_t>>();
        } else if (mem_delay_profile == "weighted-range") {
            delay_profile =
                std::make_unique<hpdcache_test_weighted_range_delay_profile<rand_gen_t>>();
        } else if (mem_delay_profile == "fixed") {
            delay_profile = std::make_unique<hpdcache_test_fixed_delay_profile<rand_gen_t>>(
                mem_read_address_delay, mem_read_data_delay, mem_write_address_delay,
                mem_write_data_delay, mem_write_ack_delay);
        } else {
            throw std::invalid_argument("unknown memory delay profile: " + mem_delay_profile);
        }
        hpdcache_test_mem_resp_model_i->set_delay_profile(*delay_profile);
        hpdcache_test_agent_i->add_sequence(seq);
        hpdcache_test_scoreboard_i->set_sequence(seq);
        hpdcache_test_scoreboard_i->set_mem_map(memory_map_i);
        hpdcache_test_scoreboard_i->set_error_limit(error_limit);
    }

    void simulate()
    {
        std::chrono::time_point<std::chrono::system_clock> start, end;
        uint64_t cycles;

        std::cout << "Starting the simulation..." << std::endl;
        std::cout << *seq << std::endl;

        cycles = 0;
        start = std::chrono::system_clock::now();
        sc_start(sc_core::SC_ZERO_TIME);

        if (trace_on)
            this->trace(trace_name);

        wbuf_flush.write(false);
        Verilated::assertOn(false);
        rst_ni = 1;
        for (cycles = 0; cycles < 5; ++cycles) {
            clk_i = 0;
            sc_start(500, sc_core::SC_PS);
            clk_i = 1;
            sc_start(500, sc_core::SC_PS);
        }
        Verilated::assertOn(true);
        rst_ni = 0;
        for (cycles = 0; cycles < 5; ++cycles) {
            clk_i = 0;
            sc_start(500, sc_core::SC_PS);
            clk_i = 1;
            sc_start(500, sc_core::SC_PS);
        }
        rst_ni = 1;
        for (; cycles < max_cycles; ++cycles) {
            clk_i = 0;
            sc_start(500, sc_core::SC_PS);
            if (Verilated::gotFinish())
                break;
            clk_i = 1;
            sc_start(500, sc_core::SC_PS);
            if (Verilated::gotFinish())
                break;
        }
        end = std::chrono::system_clock::now();
        std::cout << "Finishing the simulation..." << std::endl;

#ifdef CREATE_FILE
        instance_trace_writter()->close_file();
#endif

        int ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        std::cout << "Simulation wall clock time (sec): " << std::fixed << std::setprecision(2)
                  << (double)ms / 1000 << std::endl;
        std::cout << "Simulation real frequency       : " << std::fixed << std::setprecision(2)
                  << (double)cycles / ms << " KHz" << std::endl;
    }

    void configure_memory_map(const std::string &seq_name)
    {
        if (seq_name == "random") {
            memory_map_i->add_segment(0x00000000ULL, 0x00004000ULL, false, true,
                                      mem_map_t::WR_POLICY_RANDOM, false);
            memory_map_i->add_segment(0x40004000ULL, 0x00004000ULL, false, true,
                                      mem_map_t::WR_POLICY_WB, false);
            memory_map_i->add_segment(0x80008000ULL, 0x00004000ULL, false, true,
                                      mem_map_t::WR_POLICY_WT, false);
            memory_map_i->add_segment(0xC000C000ULL, 0x00004000ULL, true, true,
                                      mem_map_t::WR_POLICY_AUTO, false);
            memory_map_i->add_segment(0x00000000ULL, 0x00000200ULL, false, true,
                                      mem_map_t::WR_POLICY_RANDOM, true);
            memory_map_i->add_segment(0x40004000ULL, 0x00000200ULL, false, true,
                                      mem_map_t::WR_POLICY_WB, true);
            memory_map_i->add_segment(0xC000C000ULL, 0x00000200ULL, true, true,
                                      mem_map_t::WR_POLICY_AUTO, true);
        } else if (seq_name == "unique_set") {
            memory_map_i->add_segment(0x00000000ULL, 0x00004000ULL, false, true,
                                      mem_map_t::WR_POLICY_RANDOM, false);
            memory_map_i->add_segment(0x40004000ULL, 0x00004000ULL, false, true,
                                      mem_map_t::WR_POLICY_WB, false);
            memory_map_i->add_segment(0x80008000ULL, 0x00004000ULL, false, true,
                                      mem_map_t::WR_POLICY_WT, false);
            memory_map_i->add_segment(0xC000C000ULL, 0x00004000ULL, false, true,
                                      mem_map_t::WR_POLICY_AUTO, false);
        } else if (seq_name == "read") {
            memory_map_i->add_segment(0x00000000ULL, 0x00080000ULL, false, false,
                                      mem_map_t::WR_POLICY_AUTO, false);
        } else if (seq_name == "write") {
            memory_map_i->add_segment(0x00000000ULL, 0x00004000ULL, false, false,
                                      mem_map_t::WR_POLICY_AUTO, false);
        }
    }

    void set_sequence(std::string seq_name)
    {
        if (seq != nullptr) {
            std::cout << "error: only one sequence supported" << std::endl;
            exit(EXIT_FAILURE);
        }

        sequence_name = seq_name;
        configure_memory_map(seq_name);
        if (seq_name == "random") {
            seq = std::make_shared<hpdcache_test_random_seq<rand_gen_t>>("random", memory_map_i);
        } else if (seq_name == "read") {
            seq = std::make_shared<hpdcache_test_read_seq<rand_gen_t>>("read", memory_map_i);
        } else if (seq_name == "write") {
            seq = std::make_shared<hpdcache_test_write_seq<rand_gen_t>>("write", memory_map_i);
        } else if (seq_name == "unique_set") {
            seq = std::make_shared<hpdcache_test_unique_set_seq<rand_gen_t>>("unique_set",
                                                                             memory_map_i);
        } else if (seq_name == "wbuf_threshold") {
            auto s = std::make_shared<hpdcache_test_wbuf_threshold_seq<rand_gen_t>>(
                "wbuf_threshold", memory_map_i);
            s->wbuf_empty_i(wbuf_empty);
            s->mem_req_write_valid_i(mem_req_write_valid);
            s->mem_req_write_ready_i(mem_req_write_ready);
            s->mem_resp_write_valid_i(mem_resp_write_valid);
            s->mem_resp_write_ready_i(mem_resp_write_ready);
            seq = s;
        } else if (seq_name == "ecc_rtab") {
            seq =
                std::make_shared<hpdcache_test_ecc_rtab_seq<rand_gen_t>>("ecc_rtab", memory_map_i);
        } else if (seq_name == "from_trace") {
            seq = std::make_shared<hpdcache_test_from_trace_seq<rand_gen_t>>(
                "from_trace", file_name, memory_map_i);
        } else {
            std::cout << "error: sequence " << seq_name << " not found" << std::endl;
            exit(EXIT_FAILURE);
        }
    }

    void set_random_seed(unsigned long seed)
    {
        if (seed == 0) {
            std::cout << "error: random seed must be greater than 0" << std::endl;
            exit(EXIT_FAILURE);
        }
        random_seed = seed;
        srand(seed);
        memory_random_gen.seed(seed ^ 0x6d656d6f7279ULL);
    }

    void trace(const std::string tracename)
    {
#if VM_TRACE
        std::cout << "Dumping waves into " << tracename << std::endl;
        tf = std::make_shared<VerilatedVcdSc>();
        Verilated::traceEverOn(true);
        top->trace(tf.get(), 99); // Trace 99 levels of hierarchy
        tf->open(tracename.c_str());
#endif
    }

    void coverage(const std::string filename) { this->covname = filename; }

    ~hpdcache_test_env()
    {
#if VM_TRACE
        if (tf != nullptr) {
            tf->close();
        }
#endif
#if VM_COVERAGE
        if (covname != "") {
            VerilatedCov::write(covname.c_str());
        }
#endif
    }

  private:
    std::shared_ptr<Vhpdcache_wrapper> top;
    std::shared_ptr<hpdcache_test_agent> hpdcache_test_agent_i;
    std::shared_ptr<hpdcache_test_config_driver> hpdcache_test_config_driver_i;
    std::shared_ptr<mem_map_t> memory_map_i;
    std::shared_ptr<mem_resp_t> hpdcache_test_mem_resp_model_i;
    std::shared_ptr<scoreboard_t> hpdcache_test_scoreboard_i;
    unsigned long random_seed{0};
    rand_gen_t memory_random_gen;

    sc_core::sc_signal<bool> clk_i;
    sc_core::sc_signal<bool> rst_ni;
    sc_core::sc_signal<bool> wbuf_flush;
    sc_core::sc_signal<bool> core_req_valid;
    sc_core::sc_signal<bool> core_req_ready;
    sc_core::sc_signal<sc_bv<HPDCACHE_CORE_REQ_WIDTH>> core_req;
    sc_core::sc_signal<bool> core_req_abort;
    sc_core::sc_signal<sc_bv<HPDCACHE_TAG_WIDTH>> core_req_tag;
    sc_core::sc_signal<sc_bv<HPDCACHE_REQ_PMA_WIDTH>> core_req_pma;
    sc_core::sc_signal<bool> core_rsp_valid;
    sc_core::sc_signal<sc_bv<HPDCACHE_CORE_RSP_WIDTH>> core_rsp;

    sc_core::sc_signal<bool> mem_req_read_ready;
    sc_core::sc_signal<bool> mem_req_read_valid;
    sc_core::sc_signal<sc_bv<HPDCACHE_MEM_ADDR_WIDTH>> mem_req_read_addr;
    sc_core::sc_signal<sc_bv<8>> mem_req_read_len;
    sc_core::sc_signal<sc_bv<3>> mem_req_read_size;
    sc_core::sc_signal<sc_bv<HPDCACHE_MEM_ID_WIDTH>> mem_req_read_id;
    sc_core::sc_signal<sc_bv<2>> mem_req_read_command;
    sc_core::sc_signal<sc_bv<4>> mem_req_read_atomic;
    sc_core::sc_signal<bool> mem_req_read_cacheable;
    sc_core::sc_signal<bool> mem_resp_read_ready;
    sc_core::sc_signal<bool> mem_resp_read_valid;
    sc_core::sc_signal<sc_bv<2>> mem_resp_read_error;
    sc_core::sc_signal<sc_bv<HPDCACHE_MEM_ID_WIDTH>> mem_resp_read_id;
    sc_core::sc_signal<sc_bv<HPDCACHE_MEM_DATA_WIDTH>> mem_resp_read_data;
    sc_core::sc_signal<bool> mem_resp_read_last;
    sc_core::sc_signal<bool> mem_req_write_ready;
    sc_core::sc_signal<bool> mem_req_write_valid;
    sc_core::sc_signal<sc_bv<HPDCACHE_MEM_ADDR_WIDTH>> mem_req_write_addr;
    sc_core::sc_signal<sc_bv<8>> mem_req_write_len;
    sc_core::sc_signal<sc_bv<3>> mem_req_write_size;
    sc_core::sc_signal<sc_bv<HPDCACHE_MEM_ID_WIDTH>> mem_req_write_id;
    sc_core::sc_signal<sc_bv<2>> mem_req_write_command;
    sc_core::sc_signal<sc_bv<4>> mem_req_write_atomic;
    sc_core::sc_signal<bool> mem_req_write_cacheable;
    sc_core::sc_signal<bool> mem_req_write_data_ready;
    sc_core::sc_signal<bool> mem_req_write_data_valid;
    sc_core::sc_signal<sc_bv<HPDCACHE_MEM_DATA_WIDTH>> mem_req_write_data;
    sc_core::sc_signal<sc_bv<HPDCACHE_MEM_DATA_WIDTH / 8>> mem_req_write_be;
    sc_core::sc_signal<bool> mem_req_write_last;
    sc_core::sc_signal<bool> mem_resp_write_ready;
    sc_core::sc_signal<bool> mem_resp_write_valid;
    sc_core::sc_signal<bool> mem_resp_write_is_atomic;
    sc_core::sc_signal<sc_bv<2>> mem_resp_write_error;
    sc_core::sc_signal<sc_bv<HPDCACHE_MEM_ID_WIDTH>> mem_resp_write_id;

    sc_core::sc_fifo<hpdcache_test_transaction_req> sb_core_req;
    sc_core::sc_fifo<hpdcache_test_transaction_resp> sb_core_resp;
    sc_core::sc_fifo<hpdcache_test_transaction_mem_read_req> sb_mem_read_req;
    sc_core::sc_fifo<hpdcache_test_transaction_mem_read_resp> sb_mem_read_resp;
    sc_core::sc_fifo<hpdcache_test_transaction_mem_write_req> sb_mem_write_req;
    sc_core::sc_fifo<hpdcache_test_transaction_mem_write_resp> sb_mem_write_resp;

    sc_core::sc_signal<bool> evt_cache_write_miss;
    sc_core::sc_signal<bool> evt_cache_read_miss;
    sc_core::sc_signal<bool> evt_cache_dir_unc_err;
    sc_core::sc_signal<bool> evt_cache_dir_cor_err;
    sc_core::sc_signal<bool> evt_cache_dat_unc_err;
    sc_core::sc_signal<bool> evt_cache_dat_cor_err;
    sc_core::sc_signal<bool> evt_scrub_complete;
    sc_core::sc_signal<bool> evt_uncached_req;
    sc_core::sc_signal<bool> evt_cmo_req;
    sc_core::sc_signal<bool> evt_write_req;
    sc_core::sc_signal<bool> evt_read_req;
    sc_core::sc_signal<bool> evt_prefetch_req;
    sc_core::sc_signal<bool> evt_req_on_hold;
    sc_core::sc_signal<bool> evt_rtab_rollback;
    sc_core::sc_signal<bool> evt_stall_refill;
    sc_core::sc_signal<bool> evt_stall;

    sc_core::sc_signal<bool> no_inflight_requests;

    sc_core::sc_signal<bool> wbuf_empty;

    sc_core::sc_signal<bool> cfg_enable;
    sc_core::sc_signal<sc_bv<3>> cfg_wbuf_threshold;
    sc_core::sc_signal<bool> cfg_wbuf_reset_timecnt_on_write;
    sc_core::sc_signal<bool> cfg_wbuf_sequential_waw;
    sc_core::sc_signal<bool> cfg_wbuf_inhibit_write_coalescing;
    sc_core::sc_signal<bool> cfg_prefetch_updt_plru;
    sc_core::sc_signal<bool> cfg_error_on_cacheable_amo;
    sc_core::sc_signal<bool> cfg_rtab_single_entry;
    sc_core::sc_signal<bool> cfg_default_wb;
    sc_core::sc_signal<bool> cfg_scrub_enable;
    sc_core::sc_signal<sc_bv<6>> cfg_scrub_period;
    sc_core::sc_signal<bool> cfg_scrub_restart;

    sc_core::sc_fifo<hpdcache_test_runtime_config> config_update_fifo{2};
    sc_core::sc_fifo<uint64_t> config_applied_fifo{2};
};

void usage(const char *argv)
{
    std::cout << "usage: " << argv << " [options]\n"
              << "  +mem-delay-profile=<profile>  fixed or weighted-range\n"
              << "  +mem-read-address-delay=N     fixed profile delay\n"
              << "  +mem-read-data-delay=N        fixed profile delay\n"
              << "  +mem-write-address-delay=N    fixed profile delay\n"
              << "  +mem-write-data-delay=N       fixed profile delay\n"
              << "  +mem-write-ack-delay=N        fixed profile delay\n";
}

int parse_delay(const char *arg)
{
    char *end = nullptr;
    const long value = std::strtol(arg, &end, 10);
    if (*arg == '\0' || *end != '\0' || value < 0 || value > INT_MAX)
        throw std::invalid_argument(std::string("invalid delay: ") + arg);
    return static_cast<int>(value);
}

void parse_mem_delay_args(hpdcache_test_env &test, int argc, char **argv)
{
    const std::string profile_prefix = "+mem-delay-profile=";
    const std::array<std::pair<const char *, int *>, 5> delay_args = {{
        {"+mem-read-address-delay=", &test.mem_read_address_delay},
        {"+mem-read-data-delay=", &test.mem_read_data_delay},
        {"+mem-write-address-delay=", &test.mem_write_address_delay},
        {"+mem-write-data-delay=", &test.mem_write_data_delay},
        {"+mem-write-ack-delay=", &test.mem_write_ack_delay},
    }};

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg.rfind(profile_prefix, 0) == 0) {
            test.mem_delay_profile = arg.substr(profile_prefix.size());
            continue;
        }
        for (const auto &[prefix, delay] : delay_args) {
            if (arg.rfind(prefix, 0) == 0) {
                *delay = parse_delay(arg.c_str() + std::strlen(prefix));
                break;
            }
        }
    }
}

int sc_main(int argc, char **argv)
{
    hpdcache_test_env test;
    bool write_coverage_data;

    Verilated::commandArgs(argc, argv);
    try {
        for (;;) {
            int c;
            int option_index;
            static struct option long_options[] = {{"help", no_argument, 0, 'h'},
                                                   {"max-cycles", required_argument, 0, 'm'},
                                                   {"seed", required_argument, 0, 'r'},
                                                   {"log-level", required_argument, 0, 'l'},
                                                   {"trace", required_argument, 0, 't'},
                                                   {"coverage", required_argument, 0, 'c'},
                                                   {"sequence", required_argument, 0, 's'},
                                                   {"file", required_argument, 0, 'f'},
                                                   {0, 0, 0, 0}};

            option_index = 0;
            c = getopt_long(argc, argv, "hm:n:r:c:l:t:f:s:e:", long_options, &option_index);
            if (c == -1)
                break;

            switch (c) {
            case '?':
            case 'h':
                usage(argv[0]);
                return 0;
            case 'm':
                test.max_cycles = atoll(optarg);
                break;
            case 'n':
                test.max_trans = atoll(optarg);
                break;
            case 'r':
                test.set_random_seed(strtol(optarg, NULL, 0));
                break;
            case 't':
                test.trace_on = true;
                test.trace_name = optarg;
                break;
            case 'c':
                test.coverage(optarg);
                break;
            case 'l': {
                const int level = atoi(optarg);
                sc_core::sc_verbosity verbosity;

                switch (level) {
                case 0:
                    verbosity = sc_core::SC_NONE;
                    break;
                case 1:
                    verbosity = sc_core::SC_LOW;
                    break;
                case 2:
                    verbosity = sc_core::SC_MEDIUM;
                    break;
                case 3:
                    verbosity = sc_core::SC_HIGH;
                    break;
                case 4:
                    verbosity = sc_core::SC_FULL;
                    break;
                case 5:
                    verbosity = sc_core::SC_DEBUG;
                    break;
                default:
                    std::cout << "error: unsupported verbosity level" << std::endl;
                    exit(EXIT_FAILURE);
                }

                std::cout << "info: setting log level to " << level << std::endl;
                Logger::set_log_level(level);
                sc_core::sc_report_handler::set_verbosity_level(verbosity);
                break;
            }
            case 's':
                test.set_sequence(optarg);
                break;
            case 'f': {
                test.file_name = optarg;
#ifndef CREATE_FILE
                std::ifstream traceFile(test.file_name, std::ifstream::in);
                if (!traceFile.good()) {
                    std::cout << "error: trace file cannot be accessed" << std::endl;
                    exit(EXIT_FAILURE);
                }
#else
                instance_trace_writter()->open_file(optarg);
#endif
                break;
            }
            case 'e':
                test.error_limit = atoll(optarg);
                break;
            }
        }
        parse_mem_delay_args(test, argc, argv);
    } catch (const std::exception &e) {
        std::cerr << "error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    test.build();
    test.simulate();
    return 0;
}
// vim: ts=4 : sts=4 : sw=4 : et : tw=100 : spell : spelllang=en : fdm=marker
