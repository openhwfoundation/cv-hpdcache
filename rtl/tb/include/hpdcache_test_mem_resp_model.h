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
 *  Date       : October, 2024
 *  Description: Memory model for the HPDCACHE testbench
 */
#ifndef __HPDCACHE_TEST_MEM_RESP_MODEL_H__
#define __HPDCACHE_TEST_MEM_RESP_MODEL_H__

#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <systemc>
#include <vector>

#include "hpdcache_test_defs.h"
#include "hpdcache_test_mem_resp_delay_profile.h"
#include "hpdcache_test_range_distribution.h"
#include "logger.h"
#include "mem_model.h"

#define DEBUG_HPDCACHE_TEST_MEM_RESP_MODEL 1

template <class rand_gen> class hpdcache_test_mem_resp_model : public sc_module
{
  public:
    struct segment_t
    {
        uint64_t base_addr;
        uint64_t end_addr;
        bool error;

        segment_t(uint64_t base, uint64_t end, bool error)
            : base_addr(base), end_addr(end), error(error)
        {
        }
    };

    struct excl_reservation_buf_t
    {
        bool valid;
        uint64_t base_addr;
        uint64_t end_addr;
    };

    using hpdcache_mem_atomic_e = hpdcache_test_transaction_mem_req::hpdcache_mem_atomic_e;
    using hpdcache_mem_command_e = hpdcache_test_transaction_mem_req::hpdcache_mem_command_e;
    using delay_distribution_t = hpdcache_test_range_distribution<int, rand_gen>;

    sc_in<bool> clk_i;
    sc_in<bool> rst_ni;

    sc_out<bool> mem_req_read_ready_o;
    sc_in<bool> mem_req_read_valid_i;
    sc_in<sc_bv<HPDCACHE_MEM_ADDR_WIDTH>> mem_req_read_addr_i;
    sc_in<sc_bv<8>> mem_req_read_len_i;
    sc_in<sc_bv<3>> mem_req_read_size_i;
    sc_in<sc_bv<HPDCACHE_MEM_ID_WIDTH>> mem_req_read_id_i;
    sc_in<sc_bv<2>> mem_req_read_command_i;
    sc_in<sc_bv<4>> mem_req_read_atomic_i;
    sc_in<bool> mem_req_read_cacheable_i;

    sc_in<bool> mem_resp_read_ready_i;
    sc_out<bool> mem_resp_read_valid_o;
    sc_out<sc_bv<2>> mem_resp_read_error_o;
    sc_out<sc_bv<HPDCACHE_MEM_ID_WIDTH>> mem_resp_read_id_o;
    sc_out<sc_bv<HPDCACHE_MEM_DATA_WIDTH>> mem_resp_read_data_o;
    sc_out<bool> mem_resp_read_last_o;

    sc_out<bool> mem_req_write_ready_o;
    sc_in<bool> mem_req_write_valid_i;
    sc_in<sc_bv<HPDCACHE_MEM_ADDR_WIDTH>> mem_req_write_addr_i;
    sc_in<sc_bv<8>> mem_req_write_len_i;
    sc_in<sc_bv<3>> mem_req_write_size_i;
    sc_in<sc_bv<HPDCACHE_MEM_ID_WIDTH>> mem_req_write_id_i;
    sc_in<sc_bv<2>> mem_req_write_command_i;
    sc_in<sc_bv<4>> mem_req_write_atomic_i;
    sc_in<bool> mem_req_write_cacheable_i;

    sc_out<bool> mem_req_write_data_ready_o;
    sc_in<bool> mem_req_write_data_valid_i;
    sc_in<sc_bv<HPDCACHE_MEM_DATA_WIDTH>> mem_req_write_data_i;
    sc_in<sc_bv<HPDCACHE_MEM_DATA_WIDTH / 8>> mem_req_write_be_i;
    sc_in<bool> mem_req_write_last_i;

    sc_in<bool> mem_resp_write_ready_i;
    sc_out<bool> mem_resp_write_valid_o;
    sc_out<bool> mem_resp_write_is_atomic_o;
    sc_out<sc_bv<2>> mem_resp_write_error_o;
    sc_out<sc_bv<HPDCACHE_MEM_ID_WIDTH>> mem_resp_write_id_o;

    sc_fifo_out<hpdcache_test_transaction_mem_read_req> sb_mem_read_req_o;
    sc_fifo_out<hpdcache_test_transaction_mem_read_resp> sb_mem_read_resp_o;
    sc_fifo_out<hpdcache_test_transaction_mem_write_req> sb_mem_write_req_o;
    sc_fifo_out<hpdcache_test_transaction_mem_write_resp> sb_mem_write_resp_o;

    bool check_verbosity(sc_core::sc_verbosity verbosity)
    {
        return (sc_core::sc_report_handler::get_verbosity_level() >= verbosity);
    }

    hpdcache_test_mem_resp_model(sc_module_name nm)
        : sc_module(nm), read_resp_fifo(2), write_resp_fifo(2)
    {
        std::string mem_model_name;
        mem_model_name = mem_model_name + "_" + std::string(nm);
        memory_m = new mem_model(mem_model_name.c_str(), mem_model::MEM_MODEL_INIT_RANDOM);
        set_delay_profile(hpdcache_test_weighted_range_delay_profile<rand_gen>());

        SC_THREAD(read_process);
        sensitive << clk_i.neg();

        SC_THREAD(read_response_process);
        sensitive << clk_i.pos();

        SC_THREAD(write_address_process);
        sensitive << clk_i.neg();

        SC_THREAD(write_data_process);
        sensitive << clk_i.neg();

        SC_THREAD(write_process);
        sensitive << clk_i.pos();

        SC_THREAD(write_response_process);
        sensitive << clk_i.pos();
    }

    ~hpdcache_test_mem_resp_model() { delete memory_m; }

    void add_error_segment(const segment_t &s) { errorsegs.push_back(s); }

    void set_random_gen(rand_gen *rg)
    {
        this->rg = rg;
        ra_ready_delay.init(rg);
        rd_valid_delay.init(rg);
        wa_ready_delay.init(rg);
        wd_ready_delay.init(rg);
        wb_valid_delay.init(rg);
    }

    void set_delay_profile(const hpdcache_test_mem_resp_delay_profile<rand_gen> &profile)
    {
        ra_ready_delay = profile.read_address;
        rd_valid_delay = profile.read_data;
        wa_ready_delay = profile.write_address;
        wd_ready_delay = profile.write_data;
        wb_valid_delay = profile.write_acknowledgement;
        ra_ready_delay.init(this->rg);
        rd_valid_delay.init(this->rg);
        wa_ready_delay.init(this->rg);
        wd_ready_delay.init(this->rg);
        wb_valid_delay.init(this->rg);
    }

    bool within_region(uint64_t base0, uint64_t end0, uint64_t base1, uint64_t end1)
    {
        if (end0 <= base1)
            return false;
        if (base0 >= end1)
            return false;
        return true;
    }

    bool within_error_region(uint64_t base, uint64_t end)
    {
        for (const segment_t &s : errorsegs) {
            if (within_region(s.base_addr, s.end_addr, base, end))
                return s.error;
        }
        return false;
    }

    uint64_t compute_amo(hpdcache_test_transaction_mem_req::hpdcache_mem_atomic_e atop,
                         uint64_t ld_data, uint64_t st_data, unsigned bytes)
    {
        bool umax = (ld_data > st_data);
        bool smax;
        if (bytes == 4) {
            smax = ((int64_t)((int32_t)ld_data) > (int64_t)((int32_t)st_data));
        } else {
            smax = (((int64_t)ld_data) > ((int64_t)st_data));
        }

        switch (atop) {
        case hpdcache_mem_atomic_e::HPDCACHE_MEM_ATOMIC_ADD:
            return ld_data + st_data;
        case hpdcache_mem_atomic_e::HPDCACHE_MEM_ATOMIC_CLR:
            return ld_data & ~st_data;
        case hpdcache_mem_atomic_e::HPDCACHE_MEM_ATOMIC_SET:
            return ld_data | st_data;
        case hpdcache_mem_atomic_e::HPDCACHE_MEM_ATOMIC_EOR:
            return ld_data ^ st_data;
        case hpdcache_mem_atomic_e::HPDCACHE_MEM_ATOMIC_SMAX:
            return smax ? ld_data : st_data;
        case hpdcache_mem_atomic_e::HPDCACHE_MEM_ATOMIC_UMAX:
            return umax ? ld_data : st_data;
        case hpdcache_mem_atomic_e::HPDCACHE_MEM_ATOMIC_SMIN:
            return smax ? st_data : ld_data;
        case hpdcache_mem_atomic_e::HPDCACHE_MEM_ATOMIC_UMIN:
            return umax ? st_data : ld_data;
        case hpdcache_mem_atomic_e::HPDCACHE_MEM_ATOMIC_SWAP:
            return st_data;
        }

        sc_assert(false && "unknown atomic operation");
        return 0;
    }

  private:
    class mem_write_req_flit_t
    {
      public:
        uint64_t addr;
        uint32_t len;
        uint32_t size;
        uint32_t id;
        uint32_t command;
        uint32_t atomic;
        bool cacheable;

        const std::string to_string() const
        {
            std::stringstream os;

            os << "MEM_WRITE" << " / ADDR = 0x" << std::hex << addr << std::dec << " / LEN = 0d"
               << std::dec << len << std::dec << " / ID = 0x" << std::hex << id << std::dec;
            return os.str();
        }

        friend std::ostream &operator<<(std::ostream &os, const mem_write_req_flit_t &r)
        {
            os << r.to_string();
            return os;
        }
    };

    class mem_write_req_data_flit_t
    {
      public:
        sc_bv<HPDCACHE_MEM_DATA_WIDTH> data;
        sc_bv<HPDCACHE_MEM_DATA_WIDTH / 8> be;
        bool last;

        const std::string to_string() const
        {
            std::stringstream os;

            os << "MEM_WRITE_DATA" << " / DATA = 0x" << std::hex << data << std::dec << " / BE = 0x"
               << std::hex << be << std::dec << (last ? " / LAST" : "");
            return os.str();
        }

        friend std::ostream &operator<<(std::ostream &os, const mem_write_req_data_flit_t &r)
        {
            os << r.to_string();
            return os;
        }
    };

    sc_fifo<hpdcache_test_transaction_mem_read_resp> read_resp_fifo;
    sc_fifo<mem_write_req_flit_t> write_req_fifo;
    sc_fifo<mem_write_req_data_flit_t> write_req_data_fifo;
    sc_fifo<hpdcache_test_transaction_mem_write_resp> write_resp_fifo;

    std::vector<segment_t> errorsegs;
    mem_model *memory_m;
    excl_reservation_buf_t excl_buf_m[1 << HPDCACHE_MEM_ID_WIDTH];

    rand_gen *rg;
    delay_distribution_t ra_ready_delay;
    delay_distribution_t rd_valid_delay;
    delay_distribution_t wa_ready_delay;
    delay_distribution_t wd_ready_delay;
    delay_distribution_t wb_valid_delay;

    static constexpr unsigned int MEM_NOC_DATA_WORDS = HPDCACHE_MEM_DATA_WIDTH / 64;

#if SC_VERSION_MAJOR < 3
    SC_HAS_PROCESS(hpdcache_test_mem_resp_model);
#endif

    void readOperation()
    {
        hpdcache_test_transaction_mem_read_req req;
        hpdcache_test_transaction_mem_read_resp resp;

        //  consume the request from the request ports
        req.addr = mem_req_read_addr_i.read().to_uint64();
        req.len = mem_req_read_len_i.read().to_uint();
        req.size = mem_req_read_size_i.read().to_uint();
        req.id = mem_req_read_id_i.read().to_uint();
        req.command = mem_req_read_command_i.read().to_uint();
        req.atomic = mem_req_read_atomic_i.read().to_uint();
        req.cacheable = mem_req_read_cacheable_i.read();
        sb_mem_read_req_o.write(req); // send request to scoreboard

        for (int i = 0, delay = ra_ready_delay.rand(); i < delay; i++)
            wait();

        mem_req_read_ready_o.write(true);
        wait();
        mem_req_read_ready_o.write(false);

        //  check if the address is in an error segment. If it is, send a
        //  response with the error flag asserted
        uint64_t addr = req.addr;
        uint64_t end_addr = addr + (1ULL << req.size);
        if (within_error_region(addr, end_addr)) {
            for (int i = 0; i < (req.len + 1); i++) {
                resp.error = 1;
                resp.id = req.id;
                resp.last = (i == req.len);
                while (!read_resp_fifo.nb_write(resp))
                    wait();
            }
            return;
        }

        //  do the read operation on the memory array
        size_t words = (1 << req.size) / 8;
        if (words == 0)
            words = 1;

        if (req.is_ldex()) {
            const uint64_t n = 1 << req.size;
            excl_buf_m[req.id].valid = true;
            excl_buf_m[req.id].base_addr = addr;
            excl_buf_m[req.id].end_addr = addr + n;
        }

        for (int i = 0; i < (req.len + 1); i++) {
            for (int w = 0; w < words; w++) {
                uint64_t word_addr = (addr >> 3) + w;
                uint64_t ld_data = memory_m->readMemory(word_addr);
                uint64_t r = word_addr % MEM_NOC_DATA_WORDS;
                resp.data.range((r + 1) * 64 - 1, r * 64) = ld_data;

#if DEBUG_HPDCACHE_TEST_MEM_RESP_MODEL
                if (check_verbosity(sc_core::SC_DEBUG)) {
                    std::cout << sc_time_stamp().to_string()
                              << " / MEM_RESP_MODEL_DEBUG: reading memory" << " / address = 0x"
                              << std::hex << word_addr * 8 << std::dec << " / load data = 0x"
                              << std::hex << ld_data << std::dec << std::endl;
                }
#endif
            }

            //  send response
            resp.error = 0;
            resp.id = req.id;
            resp.last = (i == req.len);
            while (!read_resp_fifo.nb_write(resp))
                wait();

            addr = ((addr >> 3) + words) << 3;
        }
    }

    void writeOperation(hpdcache_test_transaction_mem_write_req req)
    {
        hpdcache_test_transaction_mem_write_resp resp;

        unsigned int command = req.command;
        unsigned bytes = (1ULL << req.size);
        uint64_t addr = req.addr;
        uint64_t end_addr = addr + bytes;
        uint64_t word_addr = addr >> 3;
        bool excl_ok = false;

        unsigned int atop = req.atomic;
        bool is_amo = ((command == hpdcache_mem_command_e::HPDCACHE_MEM_ATOMIC) &&
                       (atop != hpdcache_mem_atomic_e::HPDCACHE_MEM_ATOMIC_STEX));

        //  check if the address is in an error segment. If it is, send a
        //  response with the error flag asserted
        if (within_error_region(addr, end_addr)) {
            if (is_amo) {
                hpdcache_test_transaction_mem_read_resp read_resp;
                read_resp.data = 0;
                read_resp.error = 0;
                read_resp.id = req.id;
                read_resp.last = true;
                while (!read_resp_fifo.nb_write(read_resp))
                    wait();
            }

            resp.is_atomic = 0;
            resp.error = 1;
            resp.id = req.id;
            while (!write_resp_fifo.nb_write(resp))
                wait();
            return;
        }

        if (req.is_stex()) {
            excl_reservation_buf_t &e = excl_buf_m[req.id];
            if (e.valid) {
                e.valid = false;
                excl_ok = within_region(addr, end_addr, e.base_addr, e.end_addr);
            }
        }

        //  compute the AMO result
        uint64_t word = word_addr % MEM_NOC_DATA_WORDS;
        uint64_t ld_data;
        uint64_t st_data;
        uint64_t amo_result;

        if (is_amo) {
            unsigned offset = (addr % 8) * 8;

            ld_data = memory_m->readMemory(word_addr);
            st_data = req.data.range((word + 1) * 64 - 1, word * 64).to_uint64();
            if (bytes == 4) {
                ld_data = static_cast<uint32_t>(ld_data >> offset);
                st_data = static_cast<uint32_t>(st_data >> offset);
            }
            amo_result =
                compute_amo(static_cast<hpdcache_mem_atomic_e>(atop), ld_data, st_data, bytes);
            if (offset) {
                ld_data <<= offset;
                st_data <<= offset;
                amo_result <<= offset;
            }

#if DEBUG_HPDCACHE_TEST_MEM_RESP_MODEL
            if (check_verbosity(sc_core::SC_DEBUG)) {
                std::cout << sc_time_stamp().to_string()
                          << " / MEM_RESP_MODEL_DEBUG: computing amo word" << " / load data = 0x"
                          << std::hex << ld_data << std::dec << " / store data = 0x" << std::hex
                          << st_data << std::dec << " / amo result = 0x" << std::hex << amo_result
                          << std::dec << std::endl;
            }
#endif
        }

        //  compute the number of words to write
        if (!req.is_stex() || excl_ok) {
            size_t words = bytes / 8;
            if (words == 0)
                words = 1;

            //  do the write operation on the memory array
            for (int w = 0; w < words; w++) {
                unsigned int i = word + w;
                uint8_t be = req.be.range((i + 1) * 8 - 1, i * 8).to_uint();

                //  skip the write operation if the byte enable is all 0
                if (be == 0)
                    continue;

                st_data =
                    is_amo ? amo_result : req.data.range((i + 1) * 64 - 1, i * 64).to_uint64();
                memory_m->writeMemory(word_addr + w, st_data, be);

#if DEBUG_HPDCACHE_TEST_MEM_RESP_MODEL
                if (check_verbosity(sc_core::SC_DEBUG)) {
                    std::cout << sc_time_stamp().to_string()
                              << " / MEM_RESP_MODEL_DEBUG: writing memory" << " / address = 0x"
                              << std::hex << ((word_addr + w) * 8) << std::dec
                              << " / store data = 0x" << std::hex << st_data << std::dec
                              << " / store be = 0x" << std::hex << (uint32_t)be << std::dec
                              << std::endl;
                }
#endif
            }

            //  send the old data for AMO on the read response channel
            if (is_amo) {
                hpdcache_test_transaction_mem_read_resp read_resp;
                read_resp.data = 0;
                read_resp.data.range((word + 1) * 64 - 1, word * 64) = ld_data;
                read_resp.error = 0;
                read_resp.id = req.id;
                read_resp.last = true;
                while (!read_resp_fifo.nb_write(read_resp))
                    wait();
            }
        }

        //  send the write acknowledge on the write response channel
        resp.is_atomic = req.is_stex() && excl_ok;
        resp.error = 0;
        resp.id = req.id;
        while (!write_resp_fifo.nb_write(resp))
            wait();
    }

    void read_response_process()
    {
        hpdcache_test_transaction_mem_read_resp read_resp;

        mem_resp_read_valid_o.write(false);
        for (;;) {
            while (!read_resp_fifo.nb_read(read_resp))
                wait();
            for (int i = 0, delay = rd_valid_delay.rand(); i < delay; i++)
                wait();
            sb_mem_read_resp_o.write(read_resp); // send response to scoreboard
            mem_resp_read_valid_o.write(true);
            mem_resp_read_error_o.write(read_resp.error);
            mem_resp_read_id_o.write(read_resp.id);
            mem_resp_read_data_o.write(read_resp.data);
            mem_resp_read_last_o.write(read_resp.last);
            do
                wait();
            while (!mem_resp_read_ready_i.read());
            mem_resp_read_valid_o.write(false);
        }
    }

    void write_response_process()
    {
        hpdcache_test_transaction_mem_write_resp resp;

        mem_resp_write_valid_o.write(false);
        for (;;) {
            while (!write_resp_fifo.nb_read(resp))
                wait();
            for (int i = 0, delay = wb_valid_delay.rand(); i < delay; i++)
                wait();
            sb_mem_write_resp_o.write(resp); // send response to scoreboard
            mem_resp_write_valid_o.write(true);
            mem_resp_write_is_atomic_o.write(resp.is_atomic);
            mem_resp_write_error_o.write(resp.error);
            mem_resp_write_id_o.write(resp.id);
            do
                wait();
            while (!mem_resp_write_ready_i.read());
            mem_resp_write_valid_o.write(false);
        }
    }

    void read_process()
    {
        mem_req_read_ready_o.write(false);
        for (;;) {
            if (mem_req_read_valid_i.read()) {
                readOperation();
            } else {
                wait();
            }
        }
    }

    void write_address_process()
    {
        //
        //  This process consumes beats on the Write Channel
        //
        mem_write_req_flit_t r;
        for (;;) {
            mem_req_write_ready_o.write(false);

            //  Wait for a write request
            while (!mem_req_write_valid_i.read())
                wait();

            //  Wait for a random delay before setting the ready signal
            for (int i = 0, delay = wa_ready_delay.rand(); i < delay; ++i)
                wait();

            //  Set the ready signal
            mem_req_write_ready_o.write(true);

            //  Forward the request to the write process
            r.addr = mem_req_write_addr_i.read().to_uint64();
            r.len = mem_req_write_len_i.read().to_uint();
            r.size = mem_req_write_size_i.read().to_uint();
            r.id = mem_req_write_id_i.read().to_uint();
            r.command = mem_req_write_command_i.read().to_uint();
            r.atomic = mem_req_write_atomic_i.read().to_uint();
            r.cacheable = mem_req_write_cacheable_i.read();
            while (!write_req_fifo.nb_write(r))
                wait();

            wait();
        }
    }

    void write_data_process()
    {
        //
        //  This process consumes beats on the Write Data Channel
        //
        mem_write_req_data_flit_t r;
        for (;;) {
            mem_req_write_data_ready_o.write(false);

            //  Wait for a data beat
            while (!mem_req_write_data_valid_i.read())
                wait();

            //  Wait for a random delay before setting the ready signal
            for (int i = 0, delay = wd_ready_delay.rand(); i < delay; ++i)
                wait();

            //  Set the ready signal
            mem_req_write_data_ready_o.write(true);

            r.data = mem_req_write_data_i.read();
            r.be = mem_req_write_be_i.read();
            r.last = mem_req_write_last_i.read();
            while (!write_req_data_fifo.nb_write(r))
                wait();

            wait();
        }
    }

    void write_process()
    {
        mem_write_req_flit_t req_meta;
        mem_write_req_data_flit_t req_data;
        hpdcache_test_transaction_mem_write_req req;

        for (;;) {
            while (!write_req_fifo.nb_read(req_meta))
                wait();
            while (!write_req_data_fifo.nb_read(req_data))
                wait();
            wait();

            if (req_meta.len != 0) {
                std::cout << sc_time_stamp().to_string()
                          << " / Error: this model currently supports single"
                          << " flit transactions" << std::endl;
            }

            req.addr = req_meta.addr;
            req.len = req_meta.len;
            req.size = req_meta.size;
            req.id = req_meta.id;
            req.command = req_meta.command;
            req.atomic = req_meta.atomic;
            req.cacheable = req_meta.cacheable;
            req.data = req_data.data;
            req.be = req_data.be;
            req.last = req_data.last;

            //  send request to scoreboard
            sb_mem_write_req_o.write(req);

            //  make the write operation
            writeOperation(req);
        }
    }
};

#endif /* __HPDCACHE_TEST_MEM_RESP_MODEL_H__ */
