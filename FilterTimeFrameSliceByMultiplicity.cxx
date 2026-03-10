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

#include <channel_map_simple.hpp>
#include <channel_map_simple_item.hpp>

// 書き出しファイル名用
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

#define DEBUG 0
#define OF_DEBUG 0
#define DEBUG_order_of_TDC 1
#define dev_ip_ch 0
#define dev_chmap_simple_print_info 0
#define dev_kldc_fileout 0
#define dev_kldc_debug 1
// #define DEBUG_throughput_per_slice 1

using nestdaq::FilterTimeFrameSliceByMultiplicity;
namespace bpo = boost::program_options;

FilterTimeFrameSliceByMultiplicity::FilterTimeFrameSliceByMultiplicity()
{
}

bool FilterTimeFrameSliceByMultiplicity::ProcessSlice(TTF& tf)
{
    // everything pass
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

    uint32_t firstHit_KLDC1_U[128] = {0}; // 128 channels in KLDC1 U plane
    uint32_t firstHit_KLDC1_Up[128] = {0}; // 128 channels in KLDC1 Up plane
    uint32_t firstHit_KLDC1_Vp[128] = {0}; // 128 channels in KLDC1 Vp plane
    uint32_t firstHit_KLDC1_V[128] = {0}; // 128 channels in KLDC1 V plane
    uint32_t firstHit_KLDC2_U[128] = {0}; // 128 channels in KLDC2 U plane
    uint32_t firstHit_KLDC2_Up[128] = {0}; // 128 channels in KLDC2 Up plane
    uint32_t firstHit_KLDC2_Vp[128] = {0}; // 128 channels in KLDC2 Vp plane
    uint32_t firstHit_KLDC2_V[128] = {0}; // 128 channels in KLDC2 V plane
    bool isFirstHit_KLDC1_U[128] = {false}; // 128 channels in KLDC1 U plane
    bool isFirstHit_KLDC1_Up[128] = {false}; // 128 channels in KLDC1 Up plane
    bool isFirstHit_KLDC1_Vp[128] = {false}; // 128 channels in KLDC1 Vp plane
    bool isFirstHit_KLDC1_V[128] = {false}; // 128 channels in KLDC1 V plane
    bool isFirstHit_KLDC2_U[128] = {false}; // 128 channels in KLDC2 U plane
    bool isFirstHit_KLDC2_Up[128] = {false}; // 128 channels in KLDC2 Up plane
    bool isFirstHit_KLDC2_Vp[128] = {false}; // 128 channels in KLDC2 Vp plane
    bool isFirstHit_KLDC2_V[128] = {false}; // 128 channels in KLDC2 V plane
    /*
    生データのTDC値は同じ検出器から来るヒットであれば格納されている順番は時系列である前提
    */

    auto tfheader = tf.GetHeader();
    auto numSTF = tfheader->numSource;

    uint32_t femId;
    uint16_t ch; // 8でも十分なんだけど、255よりでかい謎のエントリーを除外するために16で受ける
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
                ch = tdc64_l.ch;
                if(ch > 255){ // skip overflow data
                    continue;
                }
                // if(tdc64_l.tdc < lftdc4n * 4){
                //     // continue; // that tdc has no do with the coincidence trigger of LF
                // }
                #if dev_ip_ch
                std::cout << "\t[FilterTimeFrameSliceByMultiplicity::ProcessSlice] femId: " << std::hex << femId << std::dec << " ch: " << static_cast<int>(ch) << std::endl;

                std::cout << "\t[FilterTimeFrameSliceByMultiplicity::ProcessSlice] ip3rd: " << std::hex << ((femId>>8) & 0xFF) << std::dec << " ip4th: " << std::hex << (femId & 0xFF) << std::dec << std::endl;
                std::cout << "\t[FilterTimeFrameSliceByMultiplicity::ProcessSlice] ch: " << static_cast<int>(ch) << std::endl;
                #endif

                detinfo = fChannelMapSimple->getDETItem( (femId >> 8) & 0xFF, (femId & 0xFF), ch);
                if(detinfo != nullptr){
                    #if dev_chmap_simple_print_info
                    fChannelMapSimple->printDETinfo(*detinfo);
                    #endif
                    if(detinfo->name == 0x4B4C4443) // 0x4B4C4443 in char: "KLDC"
                    {
                        // detinfo->decode();
                        #if 1

                        if(detinfo->plane == 0x5520) // "U "
                        {
                            if(detinfo->segment == 1){
                                #if dev_kldc_fileout
                                numKLDC1hits_U++;
                                outFile_kldc1_U << " " << tdc64_l.tdc;
                                #endif
                                #if dev_kldc_debug
                                std::cout << "KLDC1 U" << std::endl;
                                detinfo->decode();
                                #endif
                                if(isFirstHit_KLDC1_U[detinfo->channel] == false){
                                    firstHit_KLDC1_U[detinfo->channel] = tdc64_l.tdc;
                                    isFirstHit_KLDC1_U[detinfo->channel] = true;
                                }
                            }
                            else if(detinfo->segment == 2){
                                #if dev_kldc_fileout
                                numKLDC2hits_U++;
                                outFile_kldc2_U << " " << tdc64_l.tdc;
                                #endif
                                #if dev_kldc_debug
                                std::cout << "KLDC2 U" << std::endl;
                                detinfo->decode();
                                #endif
                                if(isFirstHit_KLDC2_U[detinfo->channel] == false){
                                    firstHit_KLDC2_U[detinfo->channel] = tdc64_l.tdc;
                                    isFirstHit_KLDC2_U[detinfo->channel] = true;
                                }
                            }
                        }
                        else if(detinfo->plane == 0x5550) // "Up"
                        {
                            if(detinfo->segment == 1){
                                #if dev_kldc_fileout
                                numKLDC1hits_Up++;
                                outFile_kldc1_Up << " " << tdc64_l.tdc;
                                #endif
                                #if dev_kldc_debug
                                std::cout << "KLDC1 Up" << std::endl;
                                detinfo->decode();
                                #endif
                                if(isFirstHit_KLDC1_Up[detinfo->channel] == false){
                                    firstHit_KLDC1_Up[detinfo->channel] = tdc64_l.tdc;
                                    isFirstHit_KLDC1_Up[detinfo->channel] = true;
                                }
                            }
                            else if(detinfo->segment == 2){
                                #if dev_kldc_fileout
                                numKLDC2hits_Up++;
                                outFile_kldc2_Up << " " << tdc64_l.tdc;
                                #endif
                                #if dev_kldc_debug
                                std::cout << "KLDC2 Up" << std::endl;
                                detinfo->decode();
                                #endif
                                if(isFirstHit_KLDC2_Up[detinfo->channel] == false){
                                    firstHit_KLDC2_Up[detinfo->channel] = tdc64_l.tdc;
                                    isFirstHit_KLDC2_Up[detinfo->channel] = true;
                                }
                            }
                        }
                        else if(detinfo->plane == 0x5650) // "Vp"
                        {
                            if(detinfo->segment == 1){
                                #if dev_kldc_fileout
                                numKLDC1hits_Vp++;
                                outFile_kldc1_Vp << " " << tdc64_l.tdc;
                                #endif
                                #if dev_kldc_debug
                                std::cout << "KLDC1 Vp" << std::endl;
                                detinfo->decode();
                                #endif
                                if(isFirstHit_KLDC1_Vp[detinfo->channel] == false){
                                    firstHit_KLDC1_Vp[detinfo->channel] = tdc64_l.tdc;
                                    isFirstHit_KLDC1_Vp[detinfo->channel] = true;
                                }
                            }
                            else if(detinfo->segment == 2){
                                #if dev_kldc_fileout
                                numKLDC2hits_Vp++;
                                outFile_kldc2_Vp << " " << tdc64_l.tdc;
                                #endif
                                #if dev_kldc_debug
                                std::cout << "KLDC2 Vp" << std::endl;
                                detinfo->decode();
                                #endif
                                if(isFirstHit_KLDC2_Vp[detinfo->channel] == false){
                                    firstHit_KLDC2_Vp[detinfo->channel] = tdc64_l.tdc;
                                    isFirstHit_KLDC2_Vp[detinfo->channel] = true;
                                }
                            }
                        }
                        else if(detinfo->plane == 0x5620) // "V "
                        {
                            if(detinfo->segment == 1){
                                #if dev_kldc_fileout
                                numKLDC1hits_V++;
                                outFile_kldc1_V << " " << tdc64_l.tdc;
                                #endif
                                #if dev_kldc_debug
                                std::cout << "KLDC1 V" << std::endl;
                                detinfo->decode();
                                #endif
                                if(isFirstHit_KLDC1_V[detinfo->channel] == false){
                                    firstHit_KLDC1_V[detinfo->channel] = tdc64_l.tdc;
                                    isFirstHit_KLDC1_V[detinfo->channel] = true;
                                }
                            }
                            else if(detinfo->segment == 2){
                                #if dev_kldc_fileout
                                numKLDC2hits_V++;
                                outFile_kldc2_V << " " << tdc64_l.tdc;
                                #endif
                                #if dev_kldc_debug
                                std::cout << "KLDC2 V" << std::endl;
                                detinfo->decode();
                                #endif
                                if(isFirstHit_KLDC2_V[detinfo->channel] == false){
                                    firstHit_KLDC2_V[detinfo->channel] = tdc64_l.tdc;
                                    isFirstHit_KLDC2_V[detinfo->channel] = true;
                                }
                            }
                        }
                        #endif
                    }
                }
            }
        }
    }
    #if dev_kldc_fileout
    if(numKLDC1hits_U == 0){
        outFile_kldc1_U << " -1" << std::endl;
    }
    else{
        outFile_kldc1_U << std::endl;
    }
    if(numKLDC2hits_U == 0){
        outFile_kldc2_U << " -1" << std::endl;
    }
    else{
        outFile_kldc2_U << std::endl;
    }
    if(numKLDC1hits_Up == 0){
        outFile_kldc1_Up << " -1" << std::endl;
    }
    else{
        outFile_kldc1_Up << std::endl;
    }
    if(numKLDC2hits_Up == 0){
        outFile_kldc2_Up << " -1" << std::endl;
    }
    else{
        outFile_kldc2_Up << std::endl;
    }
    if(numKLDC1hits_Vp == 0){
        outFile_kldc1_Vp << " -1" << std::endl;
    }
    else{
        outFile_kldc1_Vp << std::endl;
    }
    if(numKLDC2hits_Vp == 0){
        outFile_kldc2_Vp << " -1" << std::endl;
    }
    else{
        outFile_kldc2_Vp << std::endl;
    }
    if(numKLDC1hits_V == 0){
        outFile_kldc1_V << " -1" << std::endl;
    }
    else{
        outFile_kldc1_V << std::endl;
    }
    if(numKLDC2hits_V == 0){
        outFile_kldc2_V << " -1" << std::endl;
    }
    else{
        outFile_kldc2_V << std::endl;
    }
    // std::cout << "UTOF left: " << numUTOFLefthits << "\t" << " U1 :" << std::setfill(' ') << std::setw(5) << numKLDC1hits_U << ", U2: " << std::setfill(' ') << std::setw(5) << numKLDC2hits_U << ", Up1: " << std::setfill(' ') << std::setw(5) << numKLDC1hits_Up << ", Up2: " << std::setfill(' ') << std::setw(5) << numKLDC2hits_Up << ", Vp1: " << std::setfill(' ') << std::setw(5) << numKLDC1hits_Vp << ", Vp2: " << std::setfill(' ') << std::setw(5) << numKLDC2hits_Vp << ", V1: " << std::setfill(' ') << std::setw(5) << numKLDC1hits_V << ", V2: " << std::setfill(' ') << std::setw(5) << numKLDC2hits_V  << std::endl;
    #endif

    return false;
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
