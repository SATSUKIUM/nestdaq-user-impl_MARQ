/*
channel-mapを使って今までのTOFフィルターを動かすテスト
*/

#include <fstream>
#include <iostream>
#include <vector>
#include <memory>
#include "FilterTimeFrameSliceBySomething.h"
#include "FilterTimeFrameSliceABC.icxx"
#include "fairmq/runDevice.h"
#include "utility/MessageUtil.h"
#include "UnpackTdc.h"
#include "SubTimeFrameHeader.h"
#include "TimeFrameHeader.h"
#include "FrameContainer.h"

// 書き出しファイル名用
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

#define DEBUG 0
#define OF_DEBUG 0
#define DEBUG_order_of_TDC 1
// #define DEBUG_throughput_per_slice 1

using nestdaq::FilterTimeFrameSliceBySomething;
namespace bpo = boost::program_options;

FilterTimeFrameSliceBySomething::FilterTimeFrameSliceBySomething()
{
}
void FilterTimeFrameSliceBySomething::TTFdump(TTF& tf)
{
    int numSTF = tf.size();
    auto TFheader = tf.GetHeader();
    double numFEE = TFheader->numSource;
    #if 0
    std::cout << "tf.size() : " << numSTF << "\ntf.GetHeader->numSource : " << numFEE << std::endl;
    #endif

    #if 0
    if(TFheader->type == TimeFrame::META) // TimeFrameHeader.hによると、TimeFrame名前空間のMETAはuint16_tの1という値である
    {
        std::cout << "meta tf received" << std::endl;
    }else if(TFheader->type == TimeFrame::SLICE) // TimeFrame::SLICE == uint16_t 2
    {
        std::cout << "slice tf received" << std::endl;
    }
    #endif

    #if 0
    if(TFheader->type == TimeFrame::META){
        std::cout << "meta tf length (supposed to be fixed length?) " << "\n\ttf.GetRealLength() : " << tf.GetRealLength() << std::endl;
    }
    #endif

    int STF_count = 0;
    for(auto& stf : tf){
        auto STFheader = stf->GetHeader();
        #if 0
        std::cout << "STFheader->numMessages : " << STFheader->numMessages << std::endl; // 4かと思ったけど、5なんだよな。
        #endif
        #if 0 // timestamp dump
        if(STF_count == 0){
            std::cout << "timestamp: " << STFheader->timeSec << " [sec] " << STFheader->timeUSec << " [usec]\n";
            STF_count++;
        }
        #endif
        #if 1 // timestamp dump to file
        {
        if(STF_count == 0){
            std::ofstream of_timestamp("/home/nestdaq/kashima/run/output_timestamp.txt", std::ios::app);
            of_timestamp << "timeSec: " << STFheader->timeSec << " [sec] " << "timeUSec: " << STFheader->timeUSec << "[usec]\n";
            of_timestamp.close();
            STF_count++;
        }
        }
        #endif

        #if 0
        std::cout << "STFheader->femType : " << STFheader->femType << std::endl;
        std::cout << "STFheader->femId : " << STFheader->femId << std::endl;
        for(auto& hbf : *stf){
            double numData = 0;
            // auto& HBFheader = hbf->GetHeader();
            numData = hbf->GetNumData(); // FrameContainer.hのDataFrameクラスに実装されたメンバ関数(実態はHBFのサイズをデータタイプ(の大きさ)で割った値)
            std::cout << "hbf->GetNumData() : " << numData << std::endl;
        }
        #endif
    } 
}

double FilterTimeFrameSliceBySomething::TFRange(TTF& tf)
{
    // analyze TF(meta)

    double time_range;
    double first_hit = -1;
    double last_hit = 0;

    auto TFheader = tf.GetHeader();
    double numFEE = TFheader->numSource;

    int numSTF = tf.size();

    #if DEBUG
    std::cout << "numFEE : " << numFEE << std::endl;
    std::cout << "numSTF : " << numSTF << std::endl;
    #endif
    
    int STF_count = 0;
    for(auto& stf : tf){
        #if 0
            std::cout << "\t#stf : " << STF_count << std::endl;
            STF_count++;
        #endif
        #if 0
            std::cout << "numHBF : " << stf->size() <<std::endl;
        #endif
        auto STFheader = stf->GetHeader();
        int numHBF = STFheader->numMessages;
        #if 0
        std::cout << "numHBF : " << numHBF << " (supposed to be 4?)" << std::endl;
        #endif

        TDC64H_V3::tdc64 tdc;
        int nData = 0;
        if(STFheader->femType == SubTimeFrame::TDC64H_V3){
            if(STFheader->femId == 0xc0a802a9){ //UTOFを読み出すAMANEQ
                #if 0
                std::cout << std::hex
                    << "femId=" << STFheader->femId
                    << " femType=" << STFheader->femType
                    << " len=" << STFheader->length
                    << " hlen=" << STFheader->hLength
                    << std::dec << std::endl;
                #endif
                #if 0
                    std::cout << "AMANEQ which is in charge of R/O UTOF found" << std::endl;
                #endif

                auto& hbf = stf->at(0); // stfをループするんじゃなくて、hbfがTFSで結合されている(かも)という話を古川さんから聞いたので最初の要素だけ使ってみる。(実際、stf->size()は1だった)
                // for(auto& hbf : *stf){
                    #if 0
                        std::cout << "hbf ptr = " << hbf << std::endl;
                    #endif

                    int nData = 0;
                    nData = hbf->GetNumData();
                    if(nData == 0){
                        std::cout << "no tdc hits or error" << std::endl;
                        continue;
                    }

                    #if 0
                        std::cout << "\t\t# of TDC hits in HBF : " << nData << std::endl;
                    #endif
                    TDC64H_V3::Unpack(hbf->UncheckedAt(0), &tdc);
                    if(tdc.ch == 10){
                        #if DEBUG
                            std::cout << "\tUTOF R found" << std::endl;
                        #endif
                        if(first_hit == -1){
                            first_hit = tdc.tdc;
                        }else{
                            TDC64H_V3::Unpack(hbf->UncheckedAt(nData-1), &tdc);
                            last_hit = tdc.tdc;
                        }
                    }
                // }
            }
        }
    }

    return (last_hit - first_hit)*0.9762265*0.001;
}

bool FilterTimeFrameSliceBySomething::ProcessSlice(TTF& tf)
{
    auto t_start = std::chrono::high_resolution_clock::now();
    double elapsed_ms = 0; // このsliceの処理にかかった時間[ms]
    // elapsed_ms += std::chrono::duration<double, std::milli>(t_end - t_start).count();
    #if 0

    int numSTF = tf.size();
    std::cout << "Number of SubTimeFrames: " << numSTF << std::endl;
    for(int istf = 0; istf < numSTF; ++istf){
        auto& stf = *(tf[istf]);
        auto header = stf.GetHeader();
        std::cout << " SubTimeFrame " << istf
                  << " FEM ID: " << std::hex << header->femId
                  << " Type: " << std::dec << static_cast<int>(header->femType)
                  << " Num HB: " << stf.size()
                  << std::endl;
    }
    #endif
    //std::cout << "関数内部" << std::endl;

    // std::ofstream outFile(outputFilename_, std::ios::app);

    std::vector<std::unique_ptr<int>> t1tof_r_hits;
    std::vector<std::unique_ptr<int>> t1tof_l_hits;
    std::vector<std::unique_ptr<int>> utof_r_hits;
    std::vector<std::unique_ptr<int>> utof_l_hits;

    bool tofCondition = false;

    auto tfHeader = tf.GetHeader();
    //std::cout << "TimeFrameヘッダーサイズ: " << sizeof(*tfHeader) << " bytes" << std::endl;

    // ================ chmapからT1とUTOFのfemId, channelを調べる ===================
    uint32_t t1_r_femId, t1_l_femId, utof_r_femId, utof_l_femId;
    int t1_r_channel, t1_l_channel, utof_r_channel, utof_l_channel;
    // fe.id,fe.channel,fe.data,detector.id,detector.plane,detector.segment,detector.channel,detector.data
    chmap::ChannelTuple t1_r_det("t1", 0, 0, "right", 0);
    chmap::ChannelTuple t1_l_det("t1", 0, 0, "left", 0);
    chmap::ChannelTuple utof_r_det("utof", 0, 0, "right", 0);
    chmap::ChannelTuple utof_l_det("utof", 0, 0, "left", 0);
    chmap::ChannelTuple t1_r_fe = fChannelMap->get("fe", t1_r_det);
    chmap::ChannelTuple t1_l_fe = fChannelMap->get("fe", t1_l_det);
    chmap::ChannelTuple utof_r_fe = fChannelMap->get("fe", utof_r_det);
    chmap::ChannelTuple utof_l_fe = fChannelMap->get("fe", utof_l_det);
    // ================ chmapからT1とUTOFのfemId, channelを調べる(終わり) ===================

    #if 1
    uint32_t t1_r_femId_tmp = std::get<chmap::number_t>(t1_r_fe["id"]); // assuming ip address maximum FFFFFFFF
    uint8_t femId_1st_block = (t1_r_femId_tmp >> 24) & 0xFF;
    uint8_t femId_2nd_block = (t1_r_femId_tmp >> 16) & 0xFF;
    uint8_t femId_3rd_block = (t1_r_femId_tmp >> 8) & 0xFF;
    uint8_t femId_4th_block = (t1_r_femId_tmp) & 0xFF;
    uint32_t t1_r_channel_tmp = std::get<chmap::number_t>(t1_r_fe["channel"]);
    uint32_t t1_r_data_tmp = std::get<chmap::number_t>(t1_r_fe["data"]);

    std::cout << "T1 R femId: "
              << std::hex
              << "0x" << std::setw(2) << std::setfill('0') << static_cast<int>(femId_1st_block) << "."
              << std::setw(2) << std::setfill('0') << static_cast<int>(femId_2nd_block) << "."
              << std::setw(2) << std::setfill('0') << static_cast<int>(femId_3rd_block) << "."
              << std::setw(2) << std::setfill('0') << static_cast<int>(femId_4th_block)
              << std::dec
              << std::endl;
    std::cout << "T1 R channel: " << t1_r_channel_tmp << std::endl;
    std::cout << "T1 R data: " << t1_r_data_tmp << std::endl;
    #endif

    // =============== chmapおわり ===================

    for (auto& SubTimeFrame : tf) {
        //std::cout << "SubTimeFrame内" << std::endl;
        auto header = SubTimeFrame->GetHeader();
        auto& hbf = SubTimeFrame->at(0); // SubTimeFrameの上から１つ目のHB

        //std::cout << "SubTimeFrameヘッダーサイズ: " << sizeof(*header) << " bytes" << std::endl;
        uint64_t nData = hbf->GetNumData();

        for (int i = 0; i < nData; ++i) {
            if (header->femType == SubTimeFrame::TDC64H) {
                TDC64H::tdc64 tdc;
                TDC64H::Unpack(hbf->UncheckedAt(i), &tdc);

                if (header->femId == 0xc0a802aa) {
                    //std::cout << "64H_utofv1: " << tdc.tdc << std::endl;
                    //std::cout << "64H_t1v1: " << tdc.tdc << std::endl;
                }
            } else if (header->femType == SubTimeFrame::TDC64L) {
                TDC64L::tdc64 tdc;
                TDC64L::Unpack(hbf->UncheckedAt(i), &tdc);
                if (header->femId == 0xc0802aa9 && (tdc.ch == 10 || tdc.ch == 12)) {
                    //std::cout << "64L_utof: " << tdc.tdc << std::endl;
                    //std::cout << "64L_t1: " << tdc.tdc << std::endl;
                }
            } else if (header->femType == SubTimeFrame::TDC64H_V3) {
                TDC64H_V3::tdc64 tdc;
                TDC64H_V3::Unpack(hbf->UncheckedAt(i), &tdc);
                if (header->femId == 0xc0a802aa) {// T1を読み出すAMANEQ
                    if (tdc.ch == 12) {
                        // TOF
                        t1tof_r_hits.push_back(std::make_unique<int>(tdc.tdc));
                    } else if (tdc.ch == 10) {
                        // TOF
                        t1tof_l_hits.push_back(std::make_unique<int>(tdc.tdc));
                    }
                } else if (header->femId == 0xc0a802a9) {// UTOFを読み出すAMANEQ
                    if (tdc.ch == 10) {
                        // TOF
                        utof_r_hits.push_back(std::make_unique<int>(tdc.tdc));
                    } else if (tdc.ch == 8) {
                        // TOF
                        utof_l_hits.push_back(std::make_unique<int>(tdc.tdc));
                    }
                }
            } else if (header->femType == SubTimeFrame::TDC64L_V3) {
                TDC64L_V3::tdc64 tdc;
                TDC64L_V3::Unpack(hbf->UncheckedAt(i), &tdc);
                // Add processing for TDC64L_V3 if needed
            }

            /* マルチプリシティ前段処理
            if (wireMap.find(header->femId) != wireMap.end()) {
                Flt::Wire_map& wireMapEntry = wireMap[header->femId];
                GeoIDs[header->femId].push_back(wireMapEntry.geo);
                std::cout << "Wire ID: " << wireMapEntry.id << std::endl;
            } */
        }
    }

    // デバッグ用
/*     flt->PrintList(t1tof_r_hits, "t1tof_r_hits");
    flt->PrintList(t1tof_l_hits, "t1tof_l_hits");
    flt->PrintList(utof_r_hits, "utof_r_hits");
    flt->PrintList(utof_l_hits, "utof_l_hits"); */
    #if 0
    {
        std::ofstream outFile_sub("/home/nestdaq/kashima/run/output_per_slice_hits.txt", std::ios::app);
        outFile_sub << "ProcessSlice_called ";
        outFile_sub.close();
    }
    #endif

    // 面ごとの各ペアの平均値の計算と表示
    if ((!t1tof_r_hits.empty() || !t1tof_l_hits.empty()) && (!utof_r_hits.empty() || !utof_l_hits.empty())) {


        //auto t1_averages = flt->CalculateAveragePairs(t1tof_r_hits, t1tof_l_hits);
        //auto utof_averages = flt->CalculateAveragePairs(utof_r_hits, utof_l_hits);

        // アルゴリズム改善
        auto t1_averages = flt->CalculateAveragePairs_limited(t1tof_r_hits, t1tof_l_hits);
        auto utof_averages = flt->CalculateAveragePairs_limited(utof_r_hits, utof_l_hits);

        #if 0
         int t1_hits, utof_hits;
         t1_hits = t1_averages.size();
         utof_hits = utof_averages.size();
         { // ここに実装しちゃうと時間かかっちゃうなーーーーー
            std::ofstream outFile_sub("/home/nestdaq/kashima/run/output_per_slice_hits.txt", std::ios::app);
            outFile_sub << "T1_avg_pair: " << t1_hits << " UTOF_avg_pair: " << utof_hits << std::endl;
            outFile_sub.close();
         }
         #endif

        // std::ofstream outFile("/home/nestdaq/kashima/run/output.txt", std::ios::app);

        /*
        outFile << "T1_hits L: " << std::dec <<t1tof_l_hits.size() << " R: " << std::dec<< t1tof_r_hits.size() << " avg_pair: " << std::dec << t1_averages.size() << std::endl;
        outFile << "UTOF_hits L: " << std::dec <<utof_l_hits.size() << " R: " << std::dec<< utof_r_hits.size() << "avg_pair: " << std::dec << utof_averages.size()  << std::endl;
        outFile.close();
        */

        /*
        auto t1_L_max = *std::max_element(t1tof_l_hits.begin(), t1tof_l_hits.end());
        auto t1_L_min = *std::min_element(t1tof_l_hits.begin(), t1tof_l_hits.end());

        outFile << "T1_hits L: " << t1tof_l_hits.size()
                << " R: " << t1tof_r_hits.size()
                << " avg_pair: " << t1_averages.size()
                << " maxtdc-mintdc(means_range): " << (t1_L_max - t1_L_min)
                << std::endl;

        auto utof_L_max = *std::max_element(utof_l_hits.begin(), utof_l_hits.end());
        auto utof_L_min = *std::min_element(utof_l_hits.begin(), utof_l_hits.end());

        outFile << "UTOF_hits L: " << utof_l_hits.size()
                << " R: " << utof_r_hits.size()
                << " avg_pair: " << utof_averages.size()
                << " maxtdc-mintdc(means_range): " << (utof_L_max - utof_L_min)
                << std::endl;
        */


        // TDC幅の出力用
        /*
        if (!t1tof_l_hits.empty()) {
            auto it_max = std::max_element(t1tof_l_hits.begin(), t1tof_l_hits.end(),
                [](const std::unique_ptr<int>& a, const std::unique_ptr<int>& b){
                    return *a < *b;
                });
            auto it_min = std::min_element(t1tof_l_hits.begin(), t1tof_l_hits.end(),
                [](const std::unique_ptr<int>& a, const std::unique_ptr<int>& b){
                    return *a < *b;
                });

            int t1_L_max = **it_max;
            int t1_L_min = **it_min;

            outFile << "T1_hits L: " << t1tof_l_hits.size()
                    << " R: " << t1tof_r_hits.size()
                    << " avg_pair: " << t1_averages.size()
                    << " maxtdc-mintdc(means_range): " << (t1_L_max - t1_L_min)
                    << std::endl;
        }

        if (!utof_l_hits.empty()) {
            auto it_max = std::max_element(utof_l_hits.begin(), utof_l_hits.end(),
                [](const std::unique_ptr<int>& a, const std::unique_ptr<int>& b){
                    return *a < *b;
                });
            auto it_min = std::min_element(utof_l_hits.begin(), utof_l_hits.end(),
                [](const std::unique_ptr<int>& a, const std::unique_ptr<int>& b){
                    return *a < *b;
                });

            int utof_L_max = **it_max;
            int utof_L_min = **it_min;

            outFile << "UTOF_hits L: " << utof_l_hits.size()
                    << " R: " << utof_r_hits.size()
                    << " avg_pair: " << utof_averages.size()
                    << " maxtdc-mintdc(means_range): " << (utof_L_max - utof_L_min)
                    << std::endl;
        }
        outFile.close();
        */
        

        flt->CalculateAndPrintTOF(utof_averages, t1_averages);

        /*
        for (const auto& t1_avg : t1_averages) {
            for (const auto& utof_avg : utof_averages) {
                //最小値 最大値の順番
                // if (flt->CheckAllTOFConditions(*t1_avg, *utof_avg, t1tof_r_hits, t1tof_l_hits, utof_r_hits, utof_l_hits, -130000, -125000)) {
                // if (flt->CheckAllTOFConditions(*t1_avg, *utof_avg, t1tof_r_hits, t1tof_l_hits, utof_r_hits, utof_l_hits, -132096, -124928)) { // 122から129ns
                if (flt->CheckAllTOFConditions(*t1_avg, *utof_avg, t1tof_r_hits, t1tof_l_hits, utof_r_hits, utof_l_hits, -131584, -127488)) { // 124.5から128.5ns
                    tofCondition = true;
                    //std::cout << "合格tof: " << *utof_avg - *t1_avg << std::endl;
                    //std::cout << "min: -130000" << " " << "max: -125000" << std::endl;
                    break;
                }
           }
            if (tofCondition) break;
        }
        */


        #if DEBUG_order_of_TDC && 0
        std::cout << "\n\nall components of vector t1_averages\n";
        for(const auto& t1_avg : t1_averages){
            std::cout << *t1_avg << std::endl;
        }
        std::cout << "\n\nall components of vector utof_averages\n";
        for(const auto& utof_avg : utof_averages){
            std::cout << *utof_avg << std::endl;
        }
        #endif
        #if DEBUG_order_of_TDC && 0
        {
            std::ofstream ofs("/home/nestdaq/kashima/run/output_nhits_per_slice.txt", std::ios::app);
            ofs << "nhits_T1R: " << t1tof_r_hits.size()
                << " nhits_T1L: " << t1tof_l_hits.size()
                << " nhits_UTOFR: " << utof_r_hits.size()
                << " nhits_UTOFL: " << utof_l_hits.size()
                << " num_avg_T1: " << t1_averages.size()
                << " num_avg_UTOF: " << utof_averages.size()
                << std::endl;
            ofs.close();
        }
        #endif


        for (const auto& t1_avg : t1_averages) {
            for (const auto& utof_avg : utof_averages) {
                //最小値 最大値の順番
                if (flt->CheckAllTOFConditions(*t1_avg, *utof_avg, t1tof_r_hits, t1tof_l_hits, utof_r_hits, utof_l_hits, -131584, -127488)) { // 124.5から128.5ns
                    tofCondition = true;
                    //std::cout << "合格tof: " << *utof_avg - *t1_avg << std::endl;
                    //std::cout << "min: -130000" << " " << "max: -125000" << std::endl;
                    break;
                }
            }
            if (tofCondition) break;
        }
    }else {
        #if 1
        {
            std::ofstream outFile_sub("/home/nestdaq/kashima/run/output_per_slice_hits.txt", std::ios::app);
            outFile_sub << std::endl;
            outFile_sub.close();
        }
        #endif
    }

    auto t_end = std::chrono::high_resolution_clock::now();
    elapsed_ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();
    #if 0
    std::ofstream outFile("/home/nestdaq/kashima/run/output.txt", std::ios::app);
    outFile << "this_slice_size: " << tf.GetRealLength()
            << " elapsed_ms_per_slice: " << elapsed_ms
            << " hits_T1: " << (t1tof_r_hits.size() + t1tof_l_hits.size())/2.0
            << " hits_UTOF: " << (utof_r_hits.size() + utof_l_hits.size())/2.0
            << std::endl;
    outFile.close();
    #endif

    if (tofCondition) {
        /*// TOF フィルターデバッグ用 TDC値分布を見る用
        std::ofstream outFile("tof_output.txt", std::ios::app);
        double tof = *utof_ave - *t1tof_ave;
        outFile << *utof_ave << " " << *t1tof_ave << " " << tof << "\n";
        outFile.close();*/

        //std::cout << "関数内tofbool値: true" << std::endl;
        return true;
    }

    return false;
}

void addCustomOptions(bpo::options_description& options)
{
    using opt = FilterTimeFrameSliceBySomething::OptionKey;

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
}

std::unique_ptr<fair::mq::Device> getDevice(fair::mq::ProgOptions& /*config*/)
{
    return std::make_unique<FilterTimeFrameSliceBySomething>();
}
