// -*- c-basic-offset: 4; indent-tabs-mode: nil -*-
// #include "config.h"
#include <math.h>
#include <string.h>
#include <unistd.h>
#include <list>
#include <sstream>

#include "clock.h"
#include "compositequeue.h"
#include "connection_matrix.h"
#include "data_collector.h"
#include "eventlist.h"
#include "logfile.h"
#include "main.h"
#include "network.h"
#include "oversubscribed_cc.h"
#include "pciemodel.h"
#include "pipe.h"
#include "topology.h"
#include "uec.h"
#include "uec_logger.h"

#include "dragonfly_switch.h"
#include "dragonfly_topology.h"

EventList& eventlist = EventList::getTheEventList();

int main(int argc, char** argv) {
    Clock c(timeFromSec(5 / 100.), eventlist);

    int seed = 13;
    srand(seed);
    srandom(seed);

    // Commandline Arguments
    DragonflySwitch::RoutingStrategy routing_strategy = DragonflySwitch::MINIMAL;
    std::string topo_base_path, tm_file;
    mem_b cwnd_b = 0;
    mem_b queuesize = 88;                           // Dragonfly default (1x BDP)
    UecSrc::_load_balancing_algo = UecSrc::SOURCE;  // Only effective for SOURCE routing
    bool receiver_driven_cc = false;

    int i = 1;
    while (i < argc) {
        if (!strcmp(argv[i], "-basepath")) {
            topo_base_path = argv[i + 1];
            UecSrc::_base_host_table_path = topo_base_path;
            UecSink::_base_host_table_path = topo_base_path;
            i++;
        } else if (!strcmp(argv[i], "-routing")) {
            if (!strcmp(argv[i + 1], "MINIMAL")) {
                routing_strategy = DragonflySwitch::MINIMAL;
            } else if (!strcmp(argv[i + 1], "VALIANT")) {
                routing_strategy = DragonflySwitch::VALIANT;
            } else if (!strcmp(argv[i + 1], "UGAL_L")) {
                routing_strategy = DragonflySwitch::UGAL_L;
            } else if (!strcmp(argv[i + 1], "SOURCE")) {
                routing_strategy = DragonflySwitch::SOURCE;
            } else {
                throw std::logic_error("Routing strategy not recognized");
            }
            i++;
        } else if (!strcmp(argv[i], "-CC")) {
            if (!strcmp(argv[i + 1], "NONE")) {
                receiver_driven_cc = false;
                UecSrc::_receiver_based_cc = false;
                UecSrc::_sender_based_cc = true;
                UecSrc::_sender_cc_algo = UecSrc::CONSTANT;
            } else if (!strcmp(argv[i + 1], "SMARTT")) {
                receiver_driven_cc = false;
                UecSrc::_receiver_based_cc = false;
                UecSrc::_sender_based_cc = true;
                UecSrc::_sender_cc_algo = UecSrc::SMARTT;
            } else if (!strcmp(argv[i + 1], "SMARTT_ECN")) {
                receiver_driven_cc = false;
                UecSrc::_receiver_based_cc = false;
                UecSrc::_sender_based_cc = true;
                UecSrc::_sender_cc_algo = UecSrc::SMARTT_ECN_FIMD;
            } else if (!strcmp(argv[i + 1], "SMARTT_ECN_SIMPLE")) {
                receiver_driven_cc = false;
                UecSrc::_receiver_based_cc = false;
                UecSrc::_sender_based_cc = true;
                UecSrc::_sender_cc_algo = UecSrc::SMARTT_ECN_FIMD;
                UecSrc::_smartt_ecn_simple = true;
            } else if (!strcmp(argv[i + 1], "EQDS")) {
                receiver_driven_cc = true;
                UecSrc::_receiver_based_cc = true;
                UecSrc::_sender_based_cc = false;
                UecSrc::_sender_cc_algo = UecSrc::CONSTANT;
                UecSink::_oversubscribed_cc = false;
            } else if (!strcmp(argv[i + 1], "EQDS_OS")) {
                receiver_driven_cc = true;
                UecSrc::_receiver_based_cc = true;
                UecSrc::_sender_based_cc = false;
                UecSrc::_sender_cc_algo = UecSrc::CONSTANT;
                UecSink::_oversubscribed_cc = true;
            } else {
                throw std::logic_error("CC not recognized");
            }
            i++;
        } else if (!strcmp(argv[i], "-LB")) {
            if (!strcmp(argv[i + 1], "ECMP")) 
                UecSrc::_load_balancing_algo_strategy = UecSrc::ECMP;
            else if (!strcmp(argv[i + 1], "FLICR")) 
                UecSrc::_load_balancing_algo_strategy = UecSrc::FLICR;
            else if (!strcmp(argv[i + 1], "OPS")) 
                UecSrc::_load_balancing_algo_strategy = UecSrc::OPS;
            else if (!strcmp(argv[i + 1], "FLOW_V1")) 
                UecSrc::_load_balancing_algo_strategy = UecSrc::FLOW_V1;
            else if (!strcmp(argv[i + 1], "FLOW_V2")) 
                UecSrc::_load_balancing_algo_strategy = UecSrc::FLOW_V2;
            else 
                throw std::logic_error("LB not recognized");
            i++;
        } else if (!strcmp(argv[i], "-tm")) {
            tm_file = argv[i + 1];
            i++;
        } else if (!strcmp(argv[i], "-cwnd")) {
            cwnd_b = (mem_b)std::stoi(argv[i + 1]);
            i++;
        } else if (!strcmp(argv[i], "-q")) {
            queuesize = (mem_b)std::stoi(argv[i + 1]);
            i++;
        } else if (!strcmp(argv[i], "-p")) {
            UecSrc::_p = (uint32_t)std::stoi(argv[i + 1]);
            UecSink::_p = (uint32_t)std::stoi(argv[i + 1]);
            i++;
        } else if (!strcmp(argv[i], "-fail-percentage")) {
            DragonflyTopology::_fail_percentage = std::stod(argv[i + 1]);
            i++;
        } else if (!strcmp(argv[i], "-fail-rate")) {
            DragonflyTopology::_fail_packet_rate = std::stoi(argv[i + 1]);
            i++;
        } else if (!strcmp(argv[i], "-flow-explore-threshold")) {
            UecSrc::_explore_threshold = std::stoi(argv[i + 1]);
            i++;
        } else if (!strcmp(argv[i], "-flow-ecn-threshold")) {
            UecSrc::_ecn_threshold = std::stoi(argv[i + 1]);
            i++;
        } else if (!strcmp(argv[i], "-flow-weight-scaling")) {
            UecSrc::_weight_scaling = std::stoi(argv[i + 1]);
            i++;
        } else if (!strcmp(argv[i], "-flow-sort-insert")) {
            UecSrc::_sort_buffer_insert = std::stoi(argv[i + 1]);
            i++;
        } else if (!strcmp(argv[i], "-flow-small-flows-bias")) {
            UecSrc::_small_flows_bias = std::stoi(argv[i + 1]);
            i++;
        } else if (!strcmp(argv[i], "-flow-small-flows-threshold")) {
            UecSrc::_small_flows_threshold = std::stoi(argv[i + 1]);
            i++;
        } else if (!strcmp(argv[i], "-flow-small-flows-weight")) {
            UecSrc::_small_flows_weight = std::stod(argv[i + 1]);
            i++;
        } else {
            throw std::logic_error("Argument not recognized");
        }
        i++;
    }

    // Fixed Parameters
    queue_type qt = COMPOSITE;

    int packet_size = 4160;
    uint32_t ports = 1;

    bool trim_disable = false;
    uint16_t trim_size = 64;

    bool ecn = true;
    mem_b ecn_low = 0.2 * queuesize;
    mem_b ecn_high = 0.8 * queuesize;

    uint32_t end_time = 1000000;

    UecSrc::_path_entropy_size = 64;
    UecSrc::_enable_qa_gate = true;
    UecSink::_bytes_unacked_threshold = 0; // ACK every packet

    assert(trim_size >= 64 && trim_size <= (uint32_t)packet_size);

    Packet::set_packet_size(packet_size);
    queuesize = memFromPkt(queuesize);

    if (ecn) {
        ecn_low = memFromPkt(ecn_low);
        ecn_high = memFromPkt(ecn_high);
        DragonflyTopology::set_ecn(ecn, ecn_low, ecn_high);
    }

    eventlist.setEndtime(timeFromUs(end_time));

    // Logging
    bool log_sink = false;
    bool log_nic = false;
    bool log_flow_events = false;
    bool log_traffic = false;
    bool log_switches = false;
    bool log_queue_usage = false;

    simtime_picosec logtime = timeFromMs(0.25);

    Logfile logfile("logout.dat", eventlist);
    logfile.setStartTime(timeFromSec(0));

    UecSinkLoggerSampling* sink_logger = NULL;
    if (log_sink) {
        sink_logger = new UecSinkLoggerSampling(logtime, eventlist);
        logfile.addLogger(*sink_logger);
    }
    NicLoggerSampling* nic_logger = NULL;
    if (log_nic) {
        nic_logger = new NicLoggerSampling(logtime, eventlist);
        logfile.addLogger(*nic_logger);
    }
    TrafficLoggerSimple* traffic_logger = NULL;
    if (log_traffic) {
        traffic_logger = new TrafficLoggerSimple();
        logfile.addLogger(*traffic_logger);
    }
    FlowEventLoggerSimple* event_logger = NULL;
    if (log_flow_events) {
        event_logger = new FlowEventLoggerSimple();
        logfile.addLogger(*event_logger);
    }

    QueueLoggerFactory* qlf = 0;
    if (log_queue_usage) {
        qlf = new QueueLoggerFactory(&logfile, QueueLoggerFactory::LOGGER_EMPTY, eventlist);
        qlf->set_sample_period(timeFromUs(10.0));
    }

    htsim::DataCollector& data_collector = htsim::DataCollector::get_instance();
    htsim::CsvMetric* _global_metric = data_collector.RegisterCsvMetric(
        "globalInfo", {"linkSpeedGbps", "linkDelayNs", "packetSizeBytes", "sackThresholdBytes",
                       "queueSizeBytes", "kMinBytes", "kMaxBytes", "loadBalancingAlgo"});

    // Topology
    DragonflySwitch::set_config(routing_strategy, trim_disable, trim_size);
    DragonflyTopology* topo = new DragonflyTopology(qt, queuesize, qlf, &eventlist);
    topo->load_topology(topo_base_path);

    uint32_t no_hosts = topo->get_no_hosts();
    ConnectionMatrix* conns = new ConnectionMatrix(no_hosts);

    if (!conns->load(tm_file.c_str()))
        throw std::logic_error("Could not load connection matrix file");

    if (conns->N != no_hosts)
        throw std::logic_error("Number of nodes mismatch");

    simtime_picosec max_rtt = topo->get_max_rtt(routing_strategy, Packet::data_packet_size(),
                                                UecBasePacket::get_ack_size());
    linkspeed_bps linkspeed = topo->get_linkspeed();
    std::string link_latencies = topo->get_link_latencies();

    if (!receiver_driven_cc)
        UecSrc::initNsccParams(max_rtt, linkspeed);

    std::vector<UecPullPacer*> pacers;
    std::vector<OversubscribedCC*> oversubscribed_ccs;
    std::vector<UecNIC*> nics;

    for (size_t ix = 0; ix < no_hosts; ix++) {
        pacers.push_back(new UecPullPacer(linkspeed, 0.99,
                                          UecBasePacket::unquantize(UecSink::_credit_per_pull),
                                          eventlist, ports));
        if (UecSink::_oversubscribed_cc)
            oversubscribed_ccs.push_back(new OversubscribedCC(eventlist, pacers[ix]));
        UecNIC* nic = new UecNIC(ix, eventlist, linkspeed, ports);
        nics.push_back(nic);
        if (log_nic)
            nic_logger->monitorNic(nic);
    }

    std::list<const Route*> routes;
    std::vector<UecSrc*> uec_srcs;
    std::map<flowid_t, TriggerTarget*> flowmap;

    std::vector<connection*>* all_conns = conns->getAllConnections();

    _global_metric->LogData({std::to_string(speedAsGbps(linkspeed)), link_latencies,
                             std::to_string(Packet::data_packet_size()),
                             std::to_string(UecSink::_bytes_unacked_threshold),
                             std::to_string(queuesize), std::to_string(ecn_low),
                             std::to_string(ecn_high),
                             std::to_string(UecSrc::_load_balancing_algo)});

    UecSrc* uec_src;
    UecSink* uec_snk;

    for (size_t c = 0; c < all_conns->size(); c++) {
        connection* crt = all_conns->at(c);

        int src = crt->src;
        int dest = crt->dst;

        uec_src = new UecSrc(traffic_logger, eventlist, *nics.at(src), ports);
        if (receiver_driven_cc)
            uec_src->initRccc(cwnd_b, max_rtt);
        else
            uec_src->initNscc(cwnd_b, max_rtt);

        uec_srcs.push_back(uec_src);

        if (crt->size > 0) 
            uec_src->setFlowsize(crt->size);

        uec_src->setSrc(src);
        uec_src->setDst(dest);
        uec_src->setName("Uec_" + ntoa(src) + "_" + ntoa(dest));

        if (log_flow_events)
            uec_src->logFlowEvents(*event_logger);

        logfile.writeName(*uec_src);

        if (receiver_driven_cc)
            uec_snk = new UecSink(NULL, pacers[dest], *nics.at(dest), ports);
        else
            uec_snk = new UecSink(NULL, linkspeed, 1.1,
                                  UecBasePacket::unquantize(UecSink::_credit_per_pull), eventlist,
                                  *nics.at(dest), ports);
        uec_snk->setSrc(src);
        uec_snk->setDst(dest);

        if (UecSink::_oversubscribed_cc)
            uec_snk->setOversubscribedCC(oversubscribed_ccs[dest]);

        ((DataReceiver*)uec_snk)->setName("Uec_sink_" + ntoa(src) + "_" + ntoa(dest));
        logfile.writeName(*(DataReceiver*)uec_snk);

        if (crt->flowid) {
            uec_src->setFlowId(crt->flowid);
            uec_snk->setFlowId(crt->flowid);
            assert(flowmap.find(crt->flowid) == flowmap.end());
            flowmap[crt->flowid] = uec_src;
        }

        if (crt->trigger) {
            Trigger* trig = conns->getTrigger(crt->trigger, eventlist);
            trig->add_target(*uec_src);
        }

        if (crt->send_done_trigger) {
            Trigger* trig = conns->getTrigger(crt->send_done_trigger, eventlist);
            uec_src->setEndTrigger(*trig);
        }

        if (crt->recv_done_trigger) {
            Trigger* trig = conns->getTrigger(crt->recv_done_trigger, eventlist);
            uec_snk->setEndTrigger(*trig);
        }

        Route* srctotor = new Route();
        uint32_t src_switch = topo->get_host_switch(src);
        srctotor->push_back(topo->queues_host_switch[src][src_switch]);
        srctotor->push_back(topo->pipes_host_switch[src][src_switch]);
        srctotor->push_back(topo->queues_host_switch[src][src_switch]->getRemoteEndpoint());

        Route* dsttotor = new Route();
        uint32_t dst_switch = topo->get_host_switch(dest);
        dsttotor->push_back(topo->queues_host_switch[dest][dst_switch]);
        dsttotor->push_back(topo->pipes_host_switch[dest][dst_switch]);
        dsttotor->push_back(topo->queues_host_switch[dest][dst_switch]->getRemoteEndpoint());

        uint32_t p = 0;

        uec_src->connectPort(p, *srctotor, *dsttotor, *uec_snk, crt->start);

        topo->switches[src_switch]->addHostPort(src, uec_snk->flowId(), uec_src->getPort(p));
        topo->switches[dst_switch]->addHostPort(dest, uec_src->flowId(), uec_snk->getPort(p));

        if (log_sink)
            sink_logger->monitorSink(uec_snk);
    }

    Logged::dump_idmap();

    // Record the setup
    int pktsize = Packet::data_packet_size();
    logfile.write("# pktsize=" + ntoa(pktsize) + " bytes");
    logfile.write("# hostnicrate = " + ntoa(linkspeed / 1000000) + " Mbps");

    // Simulate
    cout << "Starting simulation" << endl;
    while (eventlist.doNextEvent()) {
        // Simulate
    }

    cout << "Done" << endl;
    int new_pkts = 0, rtx_pkts = 0, bounce_pkts = 0, rts_pkts = 0, ack_pkts = 0;
    for (size_t ix = 0; ix < uec_srcs.size(); ix++) {
        new_pkts += uec_srcs[ix]->_new_packets_sent;
        rtx_pkts += uec_srcs[ix]->_rtx_packets_sent;
        rts_pkts += uec_srcs[ix]->_rts_packets_sent;
        bounce_pkts += uec_srcs[ix]->_bounces_received;
        ack_pkts += uec_srcs[ix]->_acks_received;
    }
    cout << "New: " << new_pkts << " Rtx: " << rtx_pkts << " RTS: " << rts_pkts
         << " Bounced: " << bounce_pkts << " ACKs: " << ack_pkts << endl;

    htsim::CsvMetric* _packet_metric = data_collector.RegisterCsvMetric(
        "packetInfo", {"newPkts", "rtxPkts", "rtsPkts", "bouncePkts", "ackPkts"});
    _packet_metric->LogData({std::to_string(new_pkts), std::to_string(rtx_pkts),
                             std::to_string(rts_pkts), std::to_string(bounce_pkts),
                             std::to_string(ack_pkts)});
}
