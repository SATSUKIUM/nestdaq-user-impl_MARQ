#include <fstream>
#include <iostream>
#include <vector>
#include <memory>
#include "FilterTimeFrameSliceByMultiplicity.h"
#include "FilterTimeFrameSliceABC.icxx"
#include "fairmq/runDevice.h"
#include "utility/MessageUtil.h"
#include "UnpackTdc.h"
#include "SubTimeFrameHeader.h"
#include "TimeFrameHeader.h"
#include "FrameContainer.h"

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
    #if 1
    outFile_kldc << lftdc4n * 4;
    #endif

    uint32_t test_kldc_hits_before_coin = 0;
    uint32_t test_kldc_hits_after_coin = 0;
    uint32_t numKLDChits = 0;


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
                if(tdc64_l.tdc < lftdc4n * 4){
                    // continue; // that tdc has no do with the coincidence trigger of LF
                }
                #if dev_ip_ch
                std::cout << "\t[FilterTimeFrameSliceByMultiplicity::ProcessSlice] femId: " << std::hex << femId << std::dec << " ch: " << static_cast<int>(ch) << std::endl;
                #endif
                #if dev_ip_ch
                std::cout << "\t[FilterTimeFrameSliceByMultiplicity::ProcessSlice] ip3rd: " << std::hex << ((femId>>8) & 0xFF) << std::dec << " ip4th: " << std::hex << (femId & 0xFF) << std::dec << std::endl;
                std::cout << "\t[FilterTimeFrameSliceByMultiplicity::ProcessSlice] ch: " << static_cast<int>(ch) << std::endl;

                #endif
                detinfo = fChannelMapSimple->getDETItem( (femId >> 8) & 0xFF, (femId & 0xFF), ch);
                if(detinfo != nullptr){
                    #if dev_chmap_simple_print_info
                    fChannelMapSimple->printDETinfo(*detinfo);
                    #endif
                    if(detinfo->name == 0x4B4C4443) // 0x4B4C4443 in char: KLDC
                    {
                        numKLDChits++;
                        #if 1
                        if(detinfo->plane == 0x5520) // U
                        {
                            outFile_kldc_U << " " << tdc64_l.tdc;
                        }
                        else if(detinfo->plane == 0x5570) // Up
                        {
                            outFile_kldc_Up << " " << tdc64_l.tdc;
                        }
                        else if(detinfo->plane == 0x5670) // Vp
                        {
                            outFile_kldc_Vp << " " << tdc64_l.tdc;
                        }
                        else if(detinfo->plane == 0x5620) // V
                        {
                            outFile_kldc_V << " " << tdc64_l.tdc;
                        }
                        #endif
                    }
                }


            }
        }
        
    }
    #if 0
    std::cout << "[FilterTimeFrameSliceByMultiplicity::ProcessSlice] # of KLDC hits(around coincidence): \n\t" << "before: " << std::setfill(' ') << std::setw(5) << test_kldc_hits_before_coin << ", after: " << std::setfill(' ') << std::setw(5) << test_kldc_hits_after_coin << std::endl;
    #endif
    #if 1
    std::cout << "[FilterTimeFrameSliceByMultiplicity::ProcessSlice] # of KLDC hits: " << numKLDChits << std::endl;
    if(numKLDChits == 0){
        outFile_kldc << " -1" << std::endl; // 区切りのために-1を書き込む
    }
    else{
        outFile_kldc << std::endl;
    }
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
