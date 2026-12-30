/**
 *  SPDX-License-Identifier: Apache-2.0 WITH SHL-2.1
 */
#ifndef __HPDCACHE_TEST_CACHE_DISABLE_SEQ_H__
#define __HPDCACHE_TEST_CACHE_DISABLE_SEQ_H__

#include "hpdcache_test_defs.h"
#include "hpdcache_test_sequence.h"

//  Requests that wait in the replay table when the cache is disabled must still complete
class hpdcache_test_cache_disable_seq : public hpdcache_test_sequence<>
{
  public:
    hpdcache_test_cache_disable_seq(sc_core::sc_module_name nm, sc_core::sc_signal<bool> &enable)
        : hpdcache_test_sequence(nm, "cache_disable_seq"), enable(enable)
    {
        SC_THREAD(run);
        sensitive << clk_i.pos();
    }

  private:
    using T = hpdcache_test_transaction_req;
    sc_core::sc_signal<bool> &enable;

    //  Cycles that the memory takes to respond to a read: the requests that follow a load miss
    //  to the same cacheline are still in the replay table when the cache is disabled
    static constexpr int REFILL_DELAY = 100;

    //  Cycles to wait for the responses
    static constexpr int TIMEOUT = 5000;

    static constexpr int REQ_BYTES = HPDCACHE_REQ_DATA_WIDTH / 8;
    static constexpr int BYTES = REQ_BYTES < 8 ? REQ_BYTES : 8;

#if SC_VERSION_MAJOR < 3
    SC_HAS_PROCESS(hpdcache_test_cache_disable_seq);
#endif

    void send(T::hpdcache_req_op_e op, uint64_t addr, uint64_t wdata = 0)
    {
        const int lane = addr % REQ_BYTES;
        auto t = acquire_transaction<T>();
        t->req_op = op;
        t->req_addr = addr;
        t->req_size = BYTES == 8 ? 3 : 2;
        t->req_wdata = 0;
        t->req_wdata.range((lane + BYTES) * 8 - 1, lane * 8) = wdata;
        t->req_be = 0;
        t->req_be.range(lane + BYTES - 1, lane) = (1U << BYTES) - 1;
        t->req_sid = 0;
        t->req_tid = allocate_id();
        t->req_phys_tagged = true;
        t->req_need_rsp = (op == T::HPDCACHE_REQ_LOAD);
        t->req_uncacheable = false;
        t->req_abort = false;
        send_transaction(t, 0);
    }

    //  Disable the cache while the last requests wait for the refill
    bool disable_and_wait(const char *name)
    {
        for (int i = 0; i < REFILL_DELAY / 2; i++)
            wait();
        enable.write(false);
        for (int i = 0; (i < TIMEOUT) && ids_size(); i++)
            wait();
        std::cout << (ids_size() ? "SEQ_ERROR: cache_disable: " : "cache_disable: ") << name << ": "
                  << ids_size() << " load(s) without response" << std::endl;
        return ids_size() == 0;
    }

    bool run_test()
    {
        //  Stores: the scoreboard checks the data of the loads that follow
        send(T::HPDCACHE_REQ_LOAD, 0x1000);
        for (int i = 0; i < 3; i++)
            send(T::HPDCACHE_REQ_STORE, 0x1000 + i * BYTES, 0x11111111 * (i + 1));
        if (!disable_and_wait("stores"))
            return false;
        for (int i = 0; i < 3; i++)
            send(T::HPDCACHE_REQ_LOAD, 0x1000 + i * BYTES);
        if (!disable_and_wait("read back"))
            return false;

        //  Loads
        enable.write(true);
        wait();
        for (int i = 0; i < 3; i++)
            send(T::HPDCACHE_REQ_LOAD, 0x2000);
        return disable_and_wait("loads");
    }

    void run()
    {
        while (rst_ni == 0)
            wait();

        auto mem = get_mem_resp_model();
        mem->set_ra_ready_delay(0);
        mem->set_rd_valid_delay(REFILL_DELAY);
        wait();

        if (!run_test()) {
            Verilated::gotFinish(true);
            return;
        }

        //  ask the driver to stop
        transaction_fifo_o->write(nullptr);
    }
};

#endif // __HPDCACHE_TEST_CACHE_DISABLE_SEQ_H__
