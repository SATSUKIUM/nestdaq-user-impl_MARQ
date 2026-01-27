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
#define DEBUG_order_of_TDC 0
#define chmap_speedtest 1
#define DEBUG_chmap_speedtest 1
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
        #if 0 // timestamp dump to file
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
    auto t0 = std::chrono::high_resolution_clock::now();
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

    std::vector<std::unique_ptr<int>> t1tof_r_hits;
    std::vector<std::unique_ptr<int>> t1tof_l_hits;
    std::vector<std::unique_ptr<int>> utof_r_hits;
    std::vector<std::unique_ptr<int>> utof_l_hits;

    bool tofCondition = false;

    auto tfHeader = tf.GetHeader();
    //std::cout << "TimeFrameヘッダーサイズ: " << sizeof(*tfHeader) << " bytes" << std::endl;

    auto t1 = std::chrono::high_resolution_clock::now();
    // ================ chmapからT1とUTOFのfemId, channelを調べる ===================
    uint32_t t1_r_femId, t1_l_femId, utof_r_femId, utof_l_femId;
    int t1_r_channel, t1_l_channel, utof_r_channel, utof_l_channel;
    /*
    below mapdata format
    fe.id,fe.channel,fe.data,detector.id,detector.plane,detector.segment,detector.channel,detector.data
    */
    chmap::ChannelTuple t1_r_det("t1", 0, 0, "right", 0);
    chmap::ChannelTuple t1_l_det("t1", 0, 0, "left", 0);
    chmap::ChannelTuple utof_r_det("utof", 0, 0, "right", 0);
    chmap::ChannelTuple utof_l_det("utof", 0, 0, "left", 0);
    chmap::ChannelTuple t1_r_fe = fChannelMap->get("fe", t1_r_det);
    chmap::ChannelTuple t1_l_fe = fChannelMap->get("fe", t1_l_det);
    chmap::ChannelTuple utof_r_fe = fChannelMap->get("fe", utof_r_det);
    chmap::ChannelTuple utof_l_fe = fChannelMap->get("fe", utof_l_det);

    t1_r_femId = std::get<chmap::number_t>(t1_r_fe["id"]); // chmap::number_tってなんだっけ。使い方あってる...?
    t1_r_channel = std::get<chmap::number_t>(t1_r_fe["channel"]);
    t1_l_femId = std::get<chmap::number_t>(t1_l_fe["id"]);
    t1_l_channel = std::get<chmap::number_t>(t1_l_fe["channel"]);
    utof_r_femId = std::get<chmap::number_t>(utof_r_fe["id"]);
    utof_r_channel = std::get<chmap::number_t>(utof_r_fe["channel"]);
    utof_l_femId = std::get<chmap::number_t>(utof_l_fe["id"]);
    utof_l_channel = std::get<chmap::number_t>(utof_l_fe["channel"]);
    // ================ chmapからT1とUTOFのfemId, channelを調べる(終わり) ===================
    auto t2 = std::chrono::high_resolution_clock::now();

    #if 0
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

    #if DEBUG_chmap_speedtest
    chmap::ChannelTuple test(0xc0a802aa, 16, 0);
    chmap::ChannelTuple result = fChannelMap->get("detector", test);
    std::cout << "test contents: " << std::hex << std::get<chmap::number_t>(test[0]) << ", " << std::dec << std::get<chmap::number_t>(test[1]) << ", " << std::get<chmap::number_t>(test[2]) << std::endl;
    if(result.empty()){
        std::cout << "result is empty" << std::endl;
        return false;
    }else{
     std::cout << "result contents: " << std::get<std::string>(result[0]) << ", " << std::get<std::string>(result[3]) << std::endl;
    }
    #endif

    // =============== chmapおわり ===================
    #if chmap_speedtest
    uint64_t numTDCwords = 0;
    #endif

    for (auto& SubTimeFrame : tf) {
        auto header = SubTimeFrame->GetHeader();
        auto& hbf = SubTimeFrame->at(0);
        uint64_t nData = hbf->GetNumData();
        #if DEBUG_chmap_speedtest
        std::cout << "in SubTimeFrame loop:\n\theader->femId: " << std::hex << header->femId << std::dec << "\n\tnData: " << nData << std::endl;
        #endif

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
                #if chmap_speedtest
                numTDCwords += nData;
                #endif
                TDC64H_V3::tdc64 tdc;
                TDC64H_V3::Unpack(hbf->UncheckedAt(i), &tdc);
                uint64_t femId = header->femId;
                int input_channel = tdc.ch;
                #if DEBUG_chmap_speedtest
                std::cout << "\t\theader->femId: " << std::hex << femId << std::dec << " tdc.ch: " << input_channel << std::endl;
                #endif
                chmap::ChannelTuple TDC_word_fe(femId, input_channel, 0);
                chmap::ChannelTuple TDC_word_det = fChannelMap->get("detector", TDC_word_fe);
                #if DEBUG_chmap_speedtest
                // std::cout << "TDC_word_fe contents: " << std::hex << std::get<chmap::number_t>(TDC_word_fe[0]) << ", " << std::dec << std::get<chmap::number_t>(TDC_word_fe[1]) << ", " << std::get<chmap::number_t>(TDC_word_fe[2]) << std::endl;
                std::cout << "\t\tTDC_word_det contents: " << TDC_word_det << std::endl;
                #endif
                #if DEBUG_chmap_speedtest
                if(TDC_word_det.empty()){
                    std::cout << "\t\tTDC_word_det is empty" << std::endl;
                    continue;
                }
                #endif
                auto detname_buf = std::get<std::string>(TDC_word_det["id"]);
                #if DEBUG_chmap_speedtest
                // std::cout << "std::get<std::string>(TDC_word_det[\"id\"]): " << detname_buf << std::endl;
                #endif
                if(detname_buf == "t1"){
                    if(std::get<std::string>(TDC_word_det["channel"]) == "right"){
                        #if DEBUG_chmap_speedtest
                        std::cout << "\t\tt1 right hit found: " << tdc.tdc << std::endl;
                        #endif
                        t1tof_r_hits.push_back(std::make_unique<int>(tdc.tdc));
                    }
                    else if(std::get<std::string>(TDC_word_det["channel"]) == "left"){
                        #if DEBUG_chmap_speedtest
                        std::cout << "\t\tt1 left hit found: " << tdc.tdc << std::endl;
                        #endif
                        t1tof_l_hits.push_back(std::make_unique<int>(tdc.tdc));
                    }
                } // endif detname_buf == "t1"
                else if(detname_buf == "utof"){
                    if(std::get<std::string>(TDC_word_det["channel"]) == "right"){
                        #if DEBUG_chmap_speedtest
                        std::cout << "\t\tutof right hit found: " << tdc.tdc << std::endl;
                        #endif
                        utof_r_hits.push_back(std::make_unique<int>(tdc.tdc));
                    }
                    else if(std::get<std::string>(TDC_word_det["channel"]) == "left"){
                        #if DEBUG_chmap_speedtest
                        std::cout << "\t\tutof left hit found: " << tdc.tdc << std::endl;
                        #endif
                        utof_l_hits.push_back(std::make_unique<int>(tdc.tdc));
                    }
                } // endif detname_buf == "utof"
            } // endif header->femType == SubTimeFrame::TDC64H_V3
            else if (header->femType == SubTimeFrame::TDC64L_V3) {
                TDC64L_V3::tdc64 tdc;
                TDC64L_V3::Unpack(hbf->UncheckedAt(i), &tdc);
                // Add processing for TDC64L_V3 if needed
            }
        } // end of for (int i = 0; i < nData; ++i)
    } // end of for (auto& SubTimeFrame : tf)
    auto t3 = std::chrono::high_resolution_clock::now();

    // デバッグ用
/*     flt->PrintList(t1tof_r_hits, "t1tof_r_hits");
    flt->PrintList(t1tof_l_hits, "t1tof_l_hits");
    flt->PrintList(utof_r_hits, "utof_r_hits");
    flt->PrintList(utof_l_hits, "utof_l_hits"); */

    // 面ごとの各ペアの平均値の計算と表示
    if ((!t1tof_r_hits.empty() || !t1tof_l_hits.empty()) && (!utof_r_hits.empty() || !utof_l_hits.empty())) {

        //auto t1_averages = flt->CalculateAveragePairs(t1tof_r_hits, t1tof_l_hits);
        //auto utof_averages = flt->CalculateAveragePairs(utof_r_hits, utof_l_hits);

        // アルゴリズム改善
        auto t1_averages = flt->CalculateAveragePairs_limited(t1tof_r_hits, t1tof_l_hits);
        auto utof_averages = flt->CalculateAveragePairs_limited(utof_r_hits, utof_l_hits);

        flt->CalculateAndPrintTOF(utof_averages, t1_averages);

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
    }

    auto t4 = std::chrono::high_resolution_clock::now();
    #if chmap_speedtest
    {
        double elapsed_before_definition_of_chmap = std::chrono::duration<double, std::micro>(t1 - t0).count();
        double elapsed_chmap_definition = std::chrono::duration<double, std::micro>(t2 - t1).count();
        double elapsed_collecting_hits_of_interest = std::chrono::duration<double, std::micro>(t3 - t2).count();
        double elapsed_tof_calculation = std::chrono::duration<double, std::micro>(t4 - t3).count();
        double elapsed_total = std::chrono::duration<double, std::micro>(t4 - t0).count();
        std::ofstream ofs("/home/nestdaq/kashima/run/chmap_speedtest_output.txt", std::ios::app);
        ofs << "numTDCwords: " << numTDCwords
            << " elapsed_before_definition_of_chmap(us): " << elapsed_before_definition_of_chmap
            << " elapsed_chmap_definition(us): " << elapsed_chmap_definition
            << " elapsed_collecting_hits_of_interest(us): " << elapsed_collecting_hits_of_interest
            << " elapsed_tof_calculation(us): " << elapsed_tof_calculation
            << " elapsed_total(us): " << elapsed_total
            << std::endl;
        ofs.close();
    }
    #endif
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
