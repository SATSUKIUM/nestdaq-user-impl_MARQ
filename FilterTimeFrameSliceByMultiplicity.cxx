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


using nestdaq::FilterTimeFrameSliceBySomething;
namespace bpo = boost::program_options;

FilterTimeFrameSliceBySomething::FilterTimeFrameSliceBySomething()
{
}

bool FilterTimeFrameSliceBySomething::ProcessSlice(TTF& tf)
{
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

    auto tfHeader = tf.GetHeader();

    for (auto& SubTimeFrame : tf) {
        auto header = SubTimeFrame->GetHeader();
        auto& hbf = SubTimeFrame->at(0); // assuming TF(slice) has only one HB
        //std::cout << "\tsize of STF header: " << sizeof(*header) << " bytes" << std::endl;
        uint64_t nData = hbf->GetNumData();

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
