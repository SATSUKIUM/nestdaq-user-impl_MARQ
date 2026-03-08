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

// 書き出しファイル名用
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

#define DEBUG 0
#define OF_DEBUG 0
#define DEBUG_order_of_TDC 1
// #define DEBUG_throughput_per_slice 1

using nestdaq::FilterTimeFrameSliceByMultiplicity;
namespace bpo = boost::program_options;

FilterTimeFrameSliceByMultiplicity::FilterTimeFrameSliceByMultiplicity()
{
}

bool FilterTimeFrameSliceByMultiplicity::ProcessSlice(TTF& tf)
{
    // everything pass
    std::cout << "[FilterTimeFrameSliceByMultiplicity::ProcessSlice] lftdc4n * 4: " << lftdc4n * 4 << " ns" << std::endl;
    return true;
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
