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
 *  Description: Base class definition of the HPDCACHE test sequence
 */
#ifndef __HPDCACHE_TEST_SEQUENCE_H__
#define __HPDCACHE_TEST_SEQUENCE_H__

#include <random>
#include <systemc>
#include <utility>

#include "hpdcache_test_config.h"
#include "hpdcache_test_defs.h"
#include "hpdcache_test_mem_map.h"
#include "hpdcache_test_transaction.h"
#include "sequence.h"

template <class rand_gen = std::default_random_engine>
class hpdcache_test_sequence : public Sequence
{
  private:
    const int HPDCACHE_REQ_MAX_TRANS_ID = 1 << HPDCACHE_REQ_TRANS_ID_WIDTH;

  public:
    hpdcache_test_sequence(sc_core::sc_module_name nm, std::string seq_name,
                           std::shared_ptr<hpdcache_test_mem_map> memory_map)
        : Sequence(nm), name(seq_name), max_transactions(100), memory_map(std::move(memory_map))
    {
        std::cout << "Building " << nm << std::endl;
    }

    bool is_available_id() { return (ids.size() < HPDCACHE_REQ_MAX_TRANS_ID); }

    unsigned int allocate_id()
    {
        unsigned int id;

        assert(is_available_id());

        id = rand() % HPDCACHE_REQ_MAX_TRANS_ID;
        for (;;) {
            auto it = std::find(ids.begin(), ids.end(), id);
            if (it == ids.end()) {
                ids.insert(it, id);
                break;
            }
            id = (id + 1) % HPDCACHE_REQ_MAX_TRANS_ID;
        }
        return id;
    }

    void deallocate_id(unsigned int id)
    {
        auto it = std::find(ids.begin(), ids.end(), id);
        if (it != ids.end()) {
            ids.erase(it);
            return;
        }

        std::cout << "SEQ_ERROR: acknowledging an ID that is not currently used" << std::endl;
    }

    void set_max_transactions(size_t max_transactions)
    {
        this->max_transactions = max_transactions;
    }

    void set_random_seed(unsigned long seed) { rg.seed(seed); }

    rand_gen *get_random_gen() { return &rg; }

    template <typename distribution_t> auto random(distribution_t &distribution)
    {
        return distribution(rg);
    }

    uint64_t random_u64() { return std::uniform_int_distribution<uint64_t>()(rg); }

    template <typename value_t> value_t random_range(value_t min, value_t max)
    {
        return std::uniform_int_distribution<value_t>(min, max)(rg);
    }

    bool random_bool(double probability) { return std::bernoulli_distribution(probability)(rg); }

    std::list<unsigned int>::const_iterator ids_cbegin() { return ids.cbegin(); }

    std::list<unsigned int>::const_iterator ids_cend() { return ids.cend(); }

    const std::list<unsigned int> &get_ids() { return ids; }

    size_t ids_size() { return ids.size(); }

    void send_config(const hpdcache_test_runtime_config &config)
    {
        config_update_o.write(config);
        config_applied_i.read();
    }

    void send_transaction(std::shared_ptr<hpdcache_test_transaction_req> t, int delay = 1)
    {
        // send transaction to the driver
        transaction_fifo_o->write(t);

        // wait and consume driver acknowledgement (this is blocking)
        transaction_ret_i.read();

#ifdef CREATE_FILE
        instance_file_writter()->write_in_file(t, &delay);
#endif

        // release the previously used transaction object
        release_transaction<hpdcache_test_transaction_req>(t);
        // add some delay between two consecutive commands
        for (int i = 0; i < delay; i++)
            wait();
    }

    const std::string to_string() const
    {
        std::stringstream os;
        os << "Sequence " << name << " / Max Transactions = " << max_transactions << std::endl;
        return os.str();
    }

    friend std::ostream &operator<<(std::ostream &os, const hpdcache_test_sequence &seq)
    {
        os << seq.to_string();
        return os;
    }

  protected:
    std::list<unsigned int> ids;
    std::string name;
    size_t max_transactions;
    rand_gen rg;

    std::shared_ptr<hpdcache_test_mem_map> memory_map;

  public:
    sc_core::sc_fifo_out<hpdcache_test_runtime_config> config_update_o;
    sc_core::sc_fifo_in<uint64_t> config_applied_i;
};

#endif // __HPDCACHE_TEST_SEQUENCE_H__
