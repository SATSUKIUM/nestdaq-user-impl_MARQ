#include <fstream>
#include <iostream>
#include <vector>
#include <memory>
#include "FilterTimeFrameSliceByMultiplicity.h" // header file of this class
#include "FilterTimeFrameSliceABC.icxx" // implementation of the base class (FilterTimeFrameSliceByMultiplicity : public FilterTimeFrameSliceABC)
#include "fairmq/runDevice.h"
#include "utility/MessageUtil.h"
#include "UnpackTdc.h" // TDC64H, TDC64L
#include "SubTimeFrameHeader.h"
#include "TimeFrameHeader.h"
#include "FrameContainer.h" // TTF, TSTF, THBF, TLF(parse raw data)

#include <channel_map_direct.hpp>
#include <channel_map_simple_item.hpp>

// 書き出しファイル名用
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

#include <cmath> // クラスターの情報の出力用

#define DEBUG 0
#define OF_DEBUG 0
#define DEBUG_order_of_TDC 1
#define dev_ip_ch 0
#define dev_chmap_simple_print_info 0
#define dev_kldc_fileout 0
#define dev_kldc_firsthit_check 0
#define dev_kldc_debug 0
#define dev_fileout_multiplicity_filter_speedtest 0
// #define DEBUG_throughput_per_slice 1

using nestdaq::FilterTimeFrameSliceByMultiplicity;
namespace bpo = boost::program_options;

FilterTimeFrameSliceByMultiplicity::FilterTimeFrameSliceByMultiplicity()
{
}

std::vector<FilterTimeFrameSliceByMultiplicity::Cluster> FilterTimeFrameSliceByMultiplicity::findClusters(const bool isExistHit[256], const uint32_t firstHit[256], int minClusterSize)
{
     int sizeCluster = 0;
     std::vector<Cluster> clusters;
     Cluster cluster; // user-defined struct to store cluster info
     for(int iWire=0; iWire<256; ++iWire){
         if(isExistHit[iWire]){
             sizeCluster++;
             cluster.hits.push_back(std::make_tuple(iWire, firstHit[iWire]));
         }else{
             if(sizeCluster >= minClusterSize){
                 cluster = {sizeCluster, cluster.hits};
                 clusters.push_back(cluster);
             }
             sizeCluster = 0;
             cluster.hits.clear();
         }
     } // for(int iWire=0; iWire<256; ++iWire)
 
     // check the last cluster at the end of the loop
     if(sizeCluster >= minClusterSize){
         cluster = {sizeCluster, cluster.hits};
         clusters.push_back(cluster);
     }
 
     return clusters;
}

void FilterTimeFrameSliceByMultiplicity::printClusters(const std::vector<FilterTimeFrameSliceByMultiplicity::Cluster>& clusters)
{
    std::cout << "Print Clusters" << std::endl;

    if(clusters.size() > 0){
        std::cout << "\tNumber of clusters: " << clusters.size() << std::endl;
    }else{
        std::cout << "\tNo clusters found" << std::endl;
        return;
    }
    for(const auto& cluster : clusters){
        int N = cluster.sizeCluster;

        // wire重心
        double sumWire = 0.0;

        // tdc平均
        double sumTdc = 0.0;
        for(const auto& hit : cluster.hits){
            sumWire += std::get<0>(hit);
            sumTdc  += std::get<1>(hit);
        }

        double wireCenter = sumWire / N;
        double meanTdc = sumTdc / N;

        // tdc標準偏差
        double varTdc = 0.0;
        for(const auto& hit : cluster.hits){
            double diff = std::get<1>(hit) - meanTdc;
            varTdc += diff * diff;
        }
        double stdTdc = std::sqrt(varTdc / N);

        std::cout
            << "\t\tCluster size: " << N
            << ", wire center: " << wireCenter
            << ", TDC stddev: " << stdTdc
            << std::endl;
    }
}

bool FilterTimeFrameSliceByMultiplicity::ProcessSlice(TTF& tf)
{
    #if dev_fileout_multiplicity_filter_speedtest
    auto t_start = std::chrono::high_resolution_clock::now();
    #endif
    #if 0
    std::cout << "[FilterTimeFrameSliceByMultiplicity::ProcessSlice] lftdc4n * 4: " << lftdc4n * 4 << " ns" << std::endl;
    #endif
    #if dev_kldc_fileout
    outFile_kldc1_U << lftdc4n * 4;
    outFile_kldc1_Up << lftdc4n * 4;
    outFile_kldc1_Vp << lftdc4n * 4;
    outFile_kldc1_V << lftdc4n * 4;
    outFile_kldc2_U << lftdc4n * 4;
    outFile_kldc2_Up << lftdc4n * 4;
    outFile_kldc2_Vp << lftdc4n * 4;
    outFile_kldc2_V << lftdc4n * 4;

    uint32_t test_kldc_hits_before_coin = 0;
    uint32_t test_kldc_hits_after_coin = 0;
    uint32_t numKLDC1hits_U, numKLDC1hits_Up, numKLDC1hits_Vp, numKLDC1hits_V, numKLDC2hits_U, numKLDC2hits_Up, numKLDC2hits_Vp, numKLDC2hits_V;
    numKLDC1hits_U = 0;
    numKLDC1hits_Up = 0;
    numKLDC1hits_Vp = 0;
    numKLDC1hits_V = 0;
    numKLDC2hits_U = 0;
    numKLDC2hits_Up = 0;
    numKLDC2hits_Vp = 0;
    numKLDC2hits_V = 0;
    uint32_t numUTOFLefthits = 0;
    #endif

    /*
    UとU'を別のレイヤーとしてクラスタリングする
    */
    uint32_t firstHit_KLDC1_U[128] = {0}; // 128 channels in KLDC1 U layer
    uint32_t firstHit_KLDC1_Up[128] = {0}; // 128 channels in KLDC1 U' layer
    uint32_t firstHit_KLDC1_V[128] = {0}; // 128 channels in KLDC1 V layer
    uint32_t firstHit_KLDC1_Vp[128] = {0}; // 128 channels in KLDC1 V' layer

    uint32_t firstHit_KLDC2_U[128] = {0}; // 128 channels in KLDC2 U layer
    uint32_t firstHit_KLDC2_Up[128] = {0}; // 128 channels in KLDC2 U' layer
    uint32_t firstHit_KLDC2_V[128] = {0}; // 128 channels in KLDC2 V layer
    uint32_t firstHit_KLDC2_Vp[128] = {0}; // 128 channels in KLDC2 V' layer

    bool isExistHit_KLDC1_U[128] = {false}; // 128 channels in KLDC1 U layer
    bool isExistHit_KLDC1_Up[128] = {false}; // 128 channels in KLDC1 U' layer
    bool isExistHit_KLDC1_V[128] = {false}; // 128 channels in KLDC1 V layer
    bool isExistHit_KLDC1_Vp[128] = {false}; // 128 channels in KLDC1 V' layer

    bool isExistHit_KLDC2_U[128] = {false}; // 128 channels in KLDC2 U layer
    bool isExistHit_KLDC2_Up[128] = {false}; // 128 channels in KLDC2 U' layer
    bool isExistHit_KLDC2_V[128] = {false}; // 128 channels in KLDC2 V layer
    bool isExistHit_KLDC2_Vp[128] = {false}; // 128 channels in KLDC2 V' layer
    /*
    生データのTDC値は同じ検出器から来るヒットであれば格納されている順番は時系列である前提
    */

    auto tfheader = tf.GetHeader();
    auto numSTF = tfheader->numSource;

    uint32_t femId = 0;
    uint16_t ch = 0; // 8でも十分なんだけど、255よりでかい謎のエントリーを除外するために16で受ける
    uint32_t tdc = 0;
    uint32_t lftdc = lftdc4n * 4; // FilterTimeFrameSliceABCの持ってるfield lftdc4n
    chmap::ChannelMapSimpleItem_DET* detinfo = nullptr;
    for(auto& stf : tf){
        auto stfheader = stf->GetHeader();
        auto numHBF = stfheader->numMessages; // あとで個数確認。たぶん1つ。

        TDC64H_V3::tdc64 tdc64_h;
        TDC64L_V3::tdc64 tdc64_l;
        uint32_t nTDC = 0;
        // if(stfheader->femType == SubTimeFrame::TDC64H_V3){ // reference UTOF left
        //     auto& hbf = stf->at(0);
        //     nTDC = hbf->GetNumData();
        //     for(uint32_t iTDC=0; iTDC<nTDC; ++iTDC){
        //         TDC64H_V3::Unpack(hbf->UncheckedAt(iTDC), &tdc64_h);
        //         femId = stfheader->femId;
        //         ch = tdc64_h.ch;
        //         if(ch > 255){ // skip overflow data
        //             continue;
        //         }
        //         if(femId == 0xc0a802a9 && ch == 8){ // UTOF left
        //             std::cout << tdc64_h.tdc/1024.0 - lftdc4n * 4 << std::endl;
        //         }
        //     }
        // }else
        if(stfheader->femType == SubTimeFrame::TDC64L_V3){ // DCはlow resolution TDC
            auto& hbf = stf->at(0);
            nTDC = hbf->GetNumData();
            for(uint32_t iTDC=0; iTDC<nTDC; ++iTDC){
                TDC64L_V3::Unpack(hbf->UncheckedAt(iTDC), &tdc64_l);
                femId = stfheader->femId;
                ////////////////////////////////////////////////////
                // skip invalid data, by checking ch number
                ////////////////////////////////////////////////////
                ch = tdc64_l.ch;
                if(ch > 255){ // skip overflow data
                    continue;
                }
                ////////////////////////////////////////////////////
                // skip invalid data, by ensuring that tdc is more than the LogicFilter TDc
                ////////////////////////////////////////////////////
                tdc = tdc64_l.tdc;
                if(tdc < lftdc){
                    continue;
                }
                ////////////////////////////////////////////////////
                // TDC cut(< drift time 100 + mergin 50)
                ////////////////////////////////////////////////////
                // if(tdc > lftdc + 150){
                //     continue;
                // }


                // if(tdc64_l.tdc < lftdc4n * 4){
                //     continue; // skip: that tdc has no do with the coincidence trigger of LF
                // }
                // if(tdc64_l.tdc > (lftdc4n*4 + 150)){
                //     continue; // skip: comes after the coincidence trigger of LF by more than 150 ns, which is too long for drift time in DC
                // }
                #if dev_ip_ch
                std::cout << "\t[FilterTimeFrameSliceByMultiplicity::ProcessSlice] femId: " << std::hex << femId << std::dec << " ch: " << static_cast<int>(ch) << std::endl;

                std::cout << "\t[FilterTimeFrameSliceByMultiplicity::ProcessSlice] ip3rd: " << std::hex << ((femId>>8) & 0xFF) << std::dec << " ip4th: " << std::hex << (femId & 0xFF) << std::dec << std::endl;
                std::cout << "\t[FilterTimeFrameSliceByMultiplicity::ProcessSlice] ch: " << static_cast<int>(ch) << std::endl;
                #endif

                detinfo = fChannelMapDirect->getDETItem( (femId >> 8) & 0xFF, (femId & 0xFF), ch);
                // if(detinfo != nullptr){
                //     if(detinfo->name == 0x4B4C4443) // 0x4B4C4443 in char: "KLDC"
                //     {
                //         if(detinfo->plane == 0x5520 || detinfo->plane == 0x5520){
                //             std::cout << "detinfo->segment: " << static_cast<int>(detinfo->segment)  << "channel: " << static_cast<int>(detinfo->channel) << std::endl;
                //         }
                //     }
                // }
                // if(detinfo != nullptr){
                //     if(detinfo->channel > 255){
                //         continue;
                //     }
                // }

                ////////////////////////////////////////////////////
                // collect KLDC hits
                ////////////////////////////////////////////////////
                if(detinfo != nullptr){
                    if(detinfo->name == 0x4B4C4443) // 0x4B4C4443 in char: "KLDC"
                    {
                        if(detinfo->plane == 0x5520) // "U "
                        {
                            if(detinfo->segment == 1){
                                if(isExistHit_KLDC1_U[detinfo->channel] == false){
                                    firstHit_KLDC1_U[detinfo->channel] = tdc64_l.tdc - lftdc4n*4;
                                    isExistHit_KLDC1_U[detinfo->channel] = true;
                                }
                            }
                            else if(detinfo->segment == 2){
                                if(isExistHit_KLDC2_U[detinfo->channel] == false){
                                    firstHit_KLDC2_U[detinfo->channel] = tdc64_l.tdc - lftdc4n*4;
                                    isExistHit_KLDC2_U[detinfo->channel] = true;
                                }
                            }
                        }
                        else if(detinfo->plane == 0x5550) // "UP"
                        {
                            if(detinfo->segment == 1){
                                if(isExistHit_KLDC1_Up[detinfo->channel] == false){
                                    firstHit_KLDC1_Up[detinfo->channel] = tdc64_l.tdc - lftdc4n*4;
                                    isExistHit_KLDC1_Up[detinfo->channel] = true;
                                }
                            }
                            else if(detinfo->segment == 2){
                                if(isExistHit_KLDC2_Up[detinfo->channel] == false){
                                    firstHit_KLDC2_Up[detinfo->channel] = tdc64_l.tdc - lftdc4n*4;
                                    isExistHit_KLDC2_Up[detinfo->channel] = true;
                                }
                            }
                        }
                        else if(detinfo->plane == 0x5650) // "VP"
                        {
                            if(detinfo->segment == 1){
                                if(isExistHit_KLDC1_Vp[detinfo->channel] == false){
                                    firstHit_KLDC1_Vp[detinfo->channel] = tdc64_l.tdc - lftdc4n*4;
                                    isExistHit_KLDC1_Vp[detinfo->channel] = true;
                                }
                            }
                            else if(detinfo->segment == 2){
                                if(isExistHit_KLDC2_Vp[detinfo->channel] == false){
                                    firstHit_KLDC2_Vp[detinfo->channel] = tdc64_l.tdc - lftdc4n*4;
                                    isExistHit_KLDC2_Vp[detinfo->channel] = true;
                                }
                            }
                        }
                        else if(detinfo->plane == 0x5620) // "V "
                        {
                            if(detinfo->segment == 1){
                                if(isExistHit_KLDC1_V[detinfo->channel] == false){
                                    firstHit_KLDC1_V[detinfo->channel] = tdc64_l.tdc - lftdc4n*4;
                                    isExistHit_KLDC1_V[detinfo->channel] = true;
                                }
                            }
                            else if(detinfo->segment == 2){
                                if(isExistHit_KLDC2_V[detinfo->channel] == false){
                                    firstHit_KLDC2_V[detinfo->channel] = tdc64_l.tdc - lftdc4n*4;
                                    isExistHit_KLDC2_V[detinfo->channel] = true;
                                }
                            }
                        } // if plane is U, Up, Vp, or V
                    } // if(detinfo->name == 0x4B4C4443) // 0x4B4C4443 in char: "KLDC"
                } // if(detinfo != nullptr)
            } // for each TDC in HBF
        } // if(stfheader->femType == SubTimeFrame::TDC64L_V3)
    } // for each STF in TF

    #if 0
    std::cout << "\nIn Slice" << std::endl;
    std::cout << "KLDC1 U hits:";
    for(int iWire=0; iWire<256; ++iWire){
        if(isExistHit_KLDC1_U[iWire]){
            std::cout << " " << iWire;
        }
    }
    std::cout << std::endl;
    std::cout << "KLDC1 V hits:";
    for(int iWire=0; iWire<256; ++iWire){
        if(isExistHit_KLDC1_V[iWire]){
            std::cout << " " << iWire;
        }
    }
    std::cout << std::endl;
    std::cout << "KLDC2 U hits:";
    for(int iWire=0; iWire<256; ++iWire){
        if(isExistHit_KLDC2_U[iWire]){
            std::cout << " " << iWire;
        }
    }
    std::cout << std::endl;
    std::cout << "KLDC2 V hits:";
    for(int iWire=0; iWire<256; ++iWire){
        if(isExistHit_KLDC2_V[iWire]){
            std::cout << " " << iWire;
        }
    }
    std::cout << std::endl;
    #endif

    #if 0
    int sizeCluster = 0;
    std::vector<Cluster> clusters;
    int minClusterSize = 2; // a threshold for cluster size
    Cluster cluster; // user-defined struct to store cluster info
    for(int iWire=0; iWire<256; ++iWire){
        if(isExistHit_KLDC1_U[iWire]){
            std::vector<std::tuple<uint8_t, uint32_t>> clusterHits;
            clusterHits.push_back(std::make_tuple(iWire, firstHit_KLDC1_U[iWire]));
            for(;;++sizeCluster){
                if(iWire == 255){
                    if(sizeCluster >= minClusterSize){
                        cluster = {sizeCluster, clusterHits};
                        clusters.push_back(cluster);
                        sizeCluster = 0;
                    }
                    break;
                }
                if(isExistHit_KLDC1_U[iWire+1]){
                    ++iWire;
                    clusterHits.push_back(std::make_tuple(iWire, firstHit_KLDC1_U[iWire]));
                }
                else{
                    if(sizeCluster >= minClusterSize){
                        cluster = {sizeCluster, clusterHits};
                        clusters.push_back(cluster);
                    }
                    sizeCluster = 0;
                    break;
                }
            } // for each wire in a cluster
        } // if(isExistHit_KLDC1_U[iWire])
    } // for(int iWire=0; iWire<256; ++iWire)
    #endif

    #if dev_fileout_multiplicity_filter_speedtest
    auto t_mid = std::chrono::high_resolution_clock::now();
    #endif
    ////////////////////////////////////////////////////
    // find clusters in each combined layer which includes half-cell shifted layers
    // findClusters(std::vector<bool>& isExistHit, std::vector<uint32_t>& firstHit, int minClusterSize)
    ////////////////////////////////////////////////////
    std::vector<Cluster> clusters_KLDC1_U = findClusters(isExistHit_KLDC1_U, firstHit_KLDC1_U, 1);
    std::vector<Cluster> clusters_KLDC1_Up = findClusters(isExistHit_KLDC1_Up, firstHit_KLDC1_Up, 1);
    std::vector<Cluster> clusters_KLDC1_V = findClusters(isExistHit_KLDC1_V, firstHit_KLDC1_V, 1);
    std::vector<Cluster> clusters_KLDC1_Vp = findClusters(isExistHit_KLDC1_Vp, firstHit_KLDC1_Vp, 1);

    std::vector<Cluster> clusters_KLDC2_U = findClusters(isExistHit_KLDC2_U, firstHit_KLDC2_U, 1);
    std::vector<Cluster> clusters_KLDC2_Up = findClusters(isExistHit_KLDC2_Up, firstHit_KLDC2_Up, 1);
    std::vector<Cluster> clusters_KLDC2_V = findClusters(isExistHit_KLDC2_V, firstHit_KLDC2_V, 1);
    std::vector<Cluster> clusters_KLDC2_Vp = findClusters(isExistHit_KLDC2_Vp, firstHit_KLDC2_Vp, 1);
    #if dev_fileout_multiplicity_filter_speedtest
    auto t_afterClustering = std::chrono::high_resolution_clock::now();
    #endif

    #if 0
    std::cout << "\n\n\ncluster processing result:" << std::endl;
    std::cout << "for U layers" << std::endl;
    std::cout << "KLDC1 U clusters:" << std::endl;
    printClusters(clusters_KLDC1_U);
    std::cout << "KLDC2 U clusters:" << std::endl;
    printClusters(clusters_KLDC2_U);
    std::cout << "\nfor V layers" << std::endl;
    std::cout << "KLDC1 V clusters:" << std::endl;
    printClusters(clusters_KLDC1_V);
    std::cout << "KLDC2 V clusters:" << std::endl;
    printClusters(clusters_KLDC2_V);
    #endif

    // bool pass = clusters_KLDC1_V.size() > 0 || clusters_KLDC1_U.size() > 0 || clusters_KLDC2_U.size() > 0 || clusters_KLDC2_V.size() > 0;

    #if dev_fileout_multiplicity_filter_speedtest
    int numTotalClusters = clusters_KLDC1_U.size() + clusters_KLDC1_V.size() + clusters_KLDC2_U.size() + clusters_KLDC2_V.size();
    auto t_end = std::chrono::high_resolution_clock::now();
    auto duration_clustering = std::chrono::duration<double, std::micro>(t_afterClustering - t_mid).count();
    auto duration_other = std::chrono::duration<double, std::micro>(t_end - t_start).count() - duration_clustering;
    auto duration = duration_clustering + duration_other;
    outFile_multiplicity_filter_speedtest << tf.GetRealLength() << " " << duration << " " << duration_clustering << " " << duration_other << " " << numTotalClusters << " " << clusters_KLDC1_U.size() << " " << clusters_KLDC1_V.size() << " " << clusters_KLDC2_U.size() << " " << clusters_KLDC2_V.size() << std::endl;
    #endif

    ////////////////////////////////////////////////////
    // logic for multiplicity cut
    ////////////////////////////////////////////////////
    bool pass = false;
    #if 0
    pass = (clusters_KLDC1_U.size() + clusters_KLDC1_V.size() + clusters_KLDC2_U.size() + clusters_KLDC2_V.size()) >= 0;
    #endif
    #if 1
    int ScatteredParticleLayerCount = 0;
    if(clusters_KLDC1_V.size() >= 2){
        ScatteredParticleLayerCount++;
    }
    if(clusters_KLDC1_Vp.size() >= 2){
        ScatteredParticleLayerCount++;
    }   
    if(clusters_KLDC1_Up.size() >= 2){
        ScatteredParticleLayerCount++;
    }
    if(clusters_KLDC1_U.size() >= 2){
        ScatteredParticleLayerCount++;
    }

    if(clusters_KLDC2_U.size() >= 2){
        ScatteredParticleLayerCount++;
    }
    if(clusters_KLDC2_Up.size() >= 2){
        ScatteredParticleLayerCount++;
    }
    if(clusters_KLDC2_Vp.size() >= 2){
        ScatteredParticleLayerCount++;
    }
    if(clusters_KLDC2_V.size() >= 2){
        ScatteredParticleLayerCount++;
    }

    pass = (ScatteredParticleLayerCount >= 4);

    #endif
    return pass;
} // FilterTimeFrameSliceByMultiplicity::ProcessSlice

void addCustomOptions(bpo::options_description& options)
{
    using opt = FilterTimeFrameSliceByMultiplicity::OptionKey;

    options.add_options()
        (opt::InputChannelName.data(),
         bpo::value<std::string>()->default_value("in"),
         "Name of the input channel")
        (opt::OutputChannelName.data(),
         bpo::value<std::string>()->default_value("out"),
         "Name of the output channel")
        (opt::DQMChannelName.data(),
         bpo::value<std::string>()->default_value("dqm"),
         "Name of the data quality monitoring channel")
        (opt::PollTimeout.data(),
         bpo::value<std::string>()->default_value("1"),
         "Timeout of polling (in msec)")
        (opt::SplitMethod.data(),
         bpo::value<std::string>()->default_value("1"),
         "STF split method");
} // addCustomOptions

std::unique_ptr<fair::mq::Device> getDevice(fair::mq::ProgOptions& /*config*/)
{
    return std::make_unique<FilterTimeFrameSliceByMultiplicity>();
}
