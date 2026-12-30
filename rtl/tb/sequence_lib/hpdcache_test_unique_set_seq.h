/**
 *  Copyright 2023,2024 CEA*
 *  *Commissariat a l'Energie Atomique et aux Energies Alternatives (CEA)
 *  Copyright 2025 Inria, Universite Grenoble-Alpes, TIMA
 *
 *  SPDX-License-Identifier: Apache-2.0 WITH SHL-2.1
 *
 *  Licensed under the Solderpad Hardware License v 2.1 (the “License”); you
 *  may not use this file except in compliance with the License, or, at your
 *  option, the Apache License version 2.0. You may obtain a copy of the
 *  License at
 *
 *  https://solderpad.org/licenses/SHL-2.1/
 *
 *  Unless required by applicable law or agreed to in writing, any work
 *  distributed under the License is distributed on an “AS IS” BASIS, WITHOUT
 *  WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the
 *  License for the specific language governing permissions and limitations
 *  under the License.
 */
/**
 *  Author     : Cesar Fuguet
 *  Date       : May, 2025
 *  Description: Class definition of the HPDCACHE test unique set sequence
 */
#ifndef __HPDCACHE_TEST_UNIQUE_SET_SEQ_H__
#define __HPDCACHE_TEST_UNIQUE_SET_SEQ_H__

#include <random>
#include <systemc>

#include "hpdcache_test_defs.h"
#include "hpdcache_test_enum_distribution.h"
#include "hpdcache_test_range_distribution.h"
#include "hpdcache_test_sequence.h"

template <class rand_gen = std::default_random_engine,
          class sequence_t = hpdcache_test_sequence<rand_gen>>
class hpdcache_test_unique_set_seq : public sequence_t
{
    using mem_seg_t = typename sequence_t::hpdcache_test_memory_segment;
    using op_dist_t =
        hpdcache_test_enum_distribution<hpdcache_test_transaction_req::hpdcache_req_op_e, rand_gen>;
    using wr_policy_t =
        hpdcache_test_enum_distribution<hpdcache_test_transaction_req::hpdcache_wr_policy_hint_e,
                                        rand_gen>;

  public:
    hpdcache_test_unique_set_seq(sc_core::sc_module_name nm)
        : sequence_t(nm, "unique_set_seq"), amo_sc_do_dist(.75), need_rsp_dist(.95),
          size_dist(0, LOG2_REQ_DATA_BYTES)
    {
        SC_THREAD(run);
        sc_module::sensitive << Sequence::clk_i.pos();

        seg[0].set_base(0x00000000ULL);
        seg[0].set_length(0x00004000ULL);
        seg[0].set_uncached(false);
        seg[0].set_amo_supported(true);
        seg[0].set_wr_policy_hint(mem_seg_t::WR_POLICY_RANDOM);

        seg[1].set_base(0x40004000ULL);
        seg[1].set_length(0x00004000ULL);
        seg[1].set_uncached(false);
        seg[1].set_amo_supported(true);
        seg[1].set_wr_policy_hint(mem_seg_t::WR_POLICY_WB);

        seg[2].set_base(0x80008000ULL);
        seg[2].set_length(0x00004000ULL);
        seg[2].set_uncached(false);
        seg[3].set_amo_supported(true);
        seg[3].set_wr_policy_hint(mem_seg_t::WR_POLICY_WT);

        seg[3].set_base(0xC000C000ULL);
        seg[3].set_length(0x00004000ULL);
        seg[3].set_uncached(false);
        seg[3].set_amo_supported(true);
        seg[3].set_wr_policy_hint(mem_seg_t::WR_POLICY_AUTO);

        init_distributions();
    }

  private:
    typename sequence_t::hpdcache_test_memory_segment seg[4];
    uint64_t set;
    std::uniform_int_distribution<uint32_t> data_dist;
    std::uniform_int_distribution<uint64_t> addr_dist;
    hpdcache_test_range_distribution<int, rand_gen> delay_dist;
    std::bernoulli_distribution amo_sc_do_dist;
    std::bernoulli_distribution need_rsp_dist;
    std::uniform_int_distribution<uint32_t> size_dist;
    std::uniform_int_distribution<uint64_t> set_dist{0, HPDCACHE_SETS - 1};
    std::uniform_int_distribution<int> lrsc_inbetween_instrs_dist{0, 10};
    hpdcache_test_enum_distribution<int, rand_gen> seg_dist;
    wr_policy_t wr_policy_dist;
    op_dist_t op_dist;
    op_dist_t op_amo_dist;
    static constexpr unsigned int REQ_DATA_BYTES = HPDCACHE_REQ_DATA_WIDTH / 8;
    static constexpr unsigned int LOG2_REQ_DATA_BYTES = HPDCACHE_TEST_DEFS_LOG2(REQ_DATA_BYTES);

#if SC_VERSION_MAJOR < 3
    SC_HAS_PROCESS(hpdcache_test_unique_set_seq);
#endif

    inline sc_bv<HPDCACHE_REQ_DATA_WIDTH> create_random_data()
    {
        sc_bv<HPDCACHE_REQ_DATA_WIDTH> ret;
        for (int i = 0; i < HPDCACHE_REQ_DATA_WIDTH / 32; i++) {
            ret.range((i + 1) * 32 - 1, i * 32) = sequence_t::random(data_dist);
        }
        return ret;
    }

    inline uint32_t create_random_size(bool is_amo)
    {
        uint32_t ret = sequence_t::random(size_dist);
        if (is_amo) {
            return (ret >= 3) ? 3 : 2;
        }
        return ret;
    }

    inline uint64_t create_random_addr(uint64_t seg_base, uint64_t seg_length, uint32_t bytes)
    {
        static const uint64_t _set_mask = ((1 << HPDCACHE_SET_WIDTH) - 1);
        static const uint64_t set_mask = _set_mask << HPDCACHE_CL_OFFSET_WIDTH;
        uint64_t address;
        address = ((seg_base + (sequence_t::random(addr_dist) % seg_length)) / bytes) * bytes;
        return (address & ~set_mask) | (set << HPDCACHE_CL_OFFSET_WIDTH);
    }

    inline hpdcache_test_transaction_req::hpdcache_wr_policy_hint_e
    select_random_wr_policy(typename mem_seg_t::wr_policy_e seg_wr_policy)
    {
        if (seg_wr_policy == mem_seg_t::WR_POLICY_RANDOM) {
            return wr_policy_dist.rand();
        } else if (seg_wr_policy == mem_seg_t::WR_POLICY_WB) {
            return hpdcache_test_transaction_req::HPDCACHE_WR_POLICY_WB;
        } else if (seg_wr_policy == mem_seg_t::WR_POLICY_WT) {
            return hpdcache_test_transaction_req::HPDCACHE_WR_POLICY_WT;
        }
        return hpdcache_test_transaction_req::HPDCACHE_WR_POLICY_AUTO;
    }

    std::shared_ptr<hpdcache_test_transaction_req> create_random_transaction()
    {
        std::shared_ptr<hpdcache_test_transaction_req> t;

        bool seg_amo_supported;
        typename mem_seg_t::wr_policy_e seg_wr_policy;
        int segn;

        while (!sequence_t::is_available_id())
            wait();

        segn = seg_dist.rand();
        seg_wr_policy = seg[segn].get_wr_policy_hint();
        seg_amo_supported = seg[segn].is_amo_supported();

        t = Sequence::acquire_transaction<hpdcache_test_transaction_req>();

        //  Select operation
        if (seg_amo_supported) {
            t->req_op = op_amo_dist.rand();
        } else {
            t->req_op = op_dist.rand();
        }

        t->req_wdata = create_random_data();
        t->req_sid = 0;
        t->req_tid = sequence_t::allocate_id();
        t->req_abort = false;
        t->req_phys_tagged = false;
        t->req_wr_policy_hint = select_random_wr_policy(seg_wr_policy);

        //  Select address and size
        bool req_is_amo = t->is_amo() || t->is_amo_sc() || t->is_amo_lr();
        uint32_t sz = create_random_size(req_is_amo);
        uint32_t bytes = 1 << sz;
        uint64_t address = create_random_addr(seg[segn].get_base(), seg[segn].get_length(), bytes);
        t->req_addr = address;
        t->req_need_rsp = req_is_amo || sequence_t::random(need_rsp_dist);
        if (t->is_cmo()) {
            t->req_be = 0;
            t->req_size = 0;
            t->req_uncacheable = false;
        } else {
            uint32_t offset = address % REQ_DATA_BYTES;
            t->req_be = ((1UL << bytes) - 1) << offset;
            t->req_size = sz;
            t->req_uncacheable = seg[segn].is_uncached() ? 1 : 0;
        }
        return t;
    }

    std::shared_ptr<hpdcache_test_transaction_req> create_sc_transaction(uint64_t addr,
                                                                         bool uncacheable)
    {
        std::shared_ptr<hpdcache_test_transaction_req> t;

        while (!sequence_t::is_available_id())
            wait();

        uint32_t sz = create_random_size(true);
        uint32_t bytes = 1 << sz;
        uint64_t address = (addr / bytes) * bytes;
        uint32_t offset = address % REQ_DATA_BYTES;

        t = Sequence::acquire_transaction<hpdcache_test_transaction_req>();
        t->req_op = hpdcache_test_transaction_req::HPDCACHE_REQ_AMO_SC;
        t->req_wdata = create_random_data();
        t->req_sid = 0;
        t->req_tid = sequence_t::allocate_id();
        t->req_addr = address;
        t->req_be = ((1UL << bytes) - 1) << offset;
        t->req_size = sz;
        t->req_uncacheable = uncacheable;
        t->req_need_rsp = true;

        return t;
    }

    void run()
    {
        while (Sequence::rst_ni == 0)
            wait();

        wait();

        //  randomize the unique set for each execution
        set = sequence_t::random(set_dist);
        int lrsc_inbetween_instrs = sequence_t::random(lrsc_inbetween_instrs_dist);

        for (size_t n = 0; n < this->max_transactions; n++) {
            std::shared_ptr<hpdcache_test_transaction_req> t;
            t = create_random_transaction();

            if (t->is_amo_lr()) {
                hpdcache_test_transaction_req prev_lr = *t;
                sequence_t::send_transaction(t, delay_dist.rand());

                if (sequence_t::random(amo_sc_do_dist)) {
                    for (int i = 0; i < lrsc_inbetween_instrs; i++) {
                        t = create_random_transaction();
                        sequence_t::send_transaction(t, delay_dist.rand());
                    }

                    t = create_sc_transaction(prev_lr.req_addr.to_uint64(),
                                              prev_lr.req_uncacheable);
                    sequence_t::send_transaction(t, delay_dist.rand());
                }

                continue;
            }
            sequence_t::send_transaction(t, delay_dist.rand());
        }

        //  ask the driver to stop
        Sequence::transaction_fifo_o->write(nullptr);
    }

    void init_distributions()
    {
        delay_dist.add_value_weight(0, 0, 80);
        delay_dist.add_value_weight(1, 4, 18);
        delay_dist.add_value_weight(5, 20, 2);
        delay_dist.init(sequence_t::get_random_gen());

        seg_dist.add_value_weight(0, 25);
        seg_dist.add_value_weight(1, 25);
        seg_dist.add_value_weight(2, 25);
        seg_dist.add_value_weight(3, 25);
        seg_dist.init(sequence_t::get_random_gen());

        wr_policy_dist.add_value_weight(hpdcache_test_transaction_req::HPDCACHE_WR_POLICY_AUTO, 80);
        wr_policy_dist.add_value_weight(hpdcache_test_transaction_req::HPDCACHE_WR_POLICY_WB, 10);
        wr_policy_dist.add_value_weight(hpdcache_test_transaction_req::HPDCACHE_WR_POLICY_WT, 10);
        wr_policy_dist.init(sequence_t::get_random_gen());

        init_op_distribution(op_dist, false);
        init_op_distribution(op_amo_dist, true);
    }

    void init_op_distribution(op_dist_t &dist, bool include_amo)
    {
        using op_e = hpdcache_test_transaction_req::hpdcache_req_op_e;
        dist.add_value_weight(op_e::HPDCACHE_REQ_LOAD, 400);
        dist.add_value_weight(op_e::HPDCACHE_REQ_STORE, 350);
        dist.add_value_weight(op_e::HPDCACHE_REQ_CMO_FENCE, 10);
        dist.add_value_weight(op_e::HPDCACHE_REQ_CMO_PREFETCH, 10);
        dist.add_value_weight(op_e::HPDCACHE_REQ_CMO_FLUSH_NLINE, 10);
        dist.add_value_weight(op_e::HPDCACHE_REQ_CMO_FLUSH_ALL, 1);
        dist.add_value_weight(op_e::HPDCACHE_REQ_CMO_FLUSH_INVAL_NLINE, 10);
        dist.add_value_weight(op_e::HPDCACHE_REQ_CMO_FLUSH_INVAL_ALL, 1);
        if (include_amo) {
            dist.add_value_weight(op_e::HPDCACHE_REQ_AMO_LR, 4);
            dist.add_value_weight(op_e::HPDCACHE_REQ_AMO_SC, 4);
            dist.add_value_weight(op_e::HPDCACHE_REQ_AMO_SWAP, 4);
            dist.add_value_weight(op_e::HPDCACHE_REQ_AMO_ADD, 4);
            dist.add_value_weight(op_e::HPDCACHE_REQ_AMO_AND, 4);
            dist.add_value_weight(op_e::HPDCACHE_REQ_AMO_OR, 4);
            dist.add_value_weight(op_e::HPDCACHE_REQ_AMO_XOR, 4);
            dist.add_value_weight(op_e::HPDCACHE_REQ_AMO_MAX, 4);
            dist.add_value_weight(op_e::HPDCACHE_REQ_AMO_MAXU, 4);
            dist.add_value_weight(op_e::HPDCACHE_REQ_AMO_MIN, 4);
            dist.add_value_weight(op_e::HPDCACHE_REQ_AMO_MINU, 4);
        }
        dist.init(sequence_t::get_random_gen());
    }
};

#endif // __HPDCACHE_TEST_RANDOM_SEQ_H__
