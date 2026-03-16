/**
 * @file FilterTimeFrameSliceABC.h
 * @brief Abstract base class for filtering time frame slice
 * @date Created : 2024-05-04 12:27:57 JST
 *       Last Modified : 2024-05-23 07:19:25 JST
 *
 * @author Shinsuke OTA <ota@rcnp.osaka-u.ac.jp>
 *
 */


#ifndef NESTDAQ_FILTERTIMEFRAMESLICEABC_H
#define NESTDAQ_FILTERTIMEFRAMESLICEABC_H

#include "fairmq/Device.h"
#include "KTimer.cxx"
#include "SubTimeFrameHeader.h"
#include "TimeFrameHeader.h"
#include "FilterHeader.h"
#include "HeartbeatFrameHeader.h"
#include "FrameContainer.h"
#include "Flt.cxx"

#define dev_kldc_time_offset_check 0
#define dev_fileout_multiplicity_filter_speedtest 0
#define dev_fileout_multiplicity_filter_speedtest_CondRun 0
#define dev_fileout_multiplicity_filter_reduction_ratio 1

namespace chmap{
   class ChannelMap; // forward declaration
   class ChannelMapDirect; // forward declaration
}

namespace nestdaq {
   class FilterTimeFrameSliceABC;
}


class nestdaq::FilterTimeFrameSliceABC : public fair::mq::Device {
public:
   FilterTimeFrameSliceABC();
   virtual ~FilterTimeFrameSliceABC() override = default;

   virtual void PreRun() override;
   virtual void InitTask() override;
   virtual bool ConditionalRun() override;
   virtual void PostRun() override;


   struct OptionKey {
      static constexpr std::string_view InputChannelName {"in-chan-name"};
      static constexpr std::string_view OutputChannelName {"out-chan-name"};
      static constexpr std::string_view DQMChannelName {"out-chan-name"};
      static constexpr std::string_view PollTimeout        {"poll-timeout"};
      static constexpr std::string_view SplitMethod        {"split"};
      static constexpr std::string_view ChMapFilePath {"chmap-file-path"};
   };

protected:

   virtual bool ParseMessages(FairMQParts& inParts);

   virtual bool ProcessSlice(TTF& ) { return true; }
   virtual double TFRange(TTF& ) { return 0; }
   virtual void TTFdump(TTF& ) {}
   
   std::string fInputChannelName;
   std::string fOutputChannelName;
   std::string fName;
   uint32_t fID;
   std::string fChMapDataFilePath; // channel-map file path


   // control
   uint32_t fNextIdx;

   std::vector<KTimer> fKTimer;
   bool fDoCheck;

   /***********************************************************************
    * Structure of inParts from TimeFrameSlicerByLogicTiming
    * TFH (meta info)
    * LF block(= LF header + LF TDC block(=LF TDC header + LF TDC data)))
    * STF block(= STF header + HBF block(= HBF header + HBF data))
    * STF block(= STF header + HBF block(= HBF header + HBF data))
    * ...
    * TFH (sliced data)(if any)
    * STF block(= STF header + HBF block(= HBF header + HBF data))
    * STF block(= STF header + HBF block(= HBF header + HBF data))
    * ...
    * TFH (sliced data)(if any)
    * ...
    * TFH (meta info)
    * LF block
    * STF block
    * ...
    * ...(four times in total)
    ***********************************************************************/
   std::vector<TTF> fTFs; // time frame
   TLF fLF; // logic filter
   std::vector<TLF> fLFs; // logic filter
   uint32_t lftdc4n; // 4ns-unit TDC of the coincidence trigger of LogicFilter in the current slice (for High-level-filter)
   std::unique_ptr<Flt> flt = std::make_unique<Flt>();
   std::map<uint64_t, Flt::Wire_map> wireMap; 



   // output
   int fNumDestination {0};
   uint32_t fDirection {0};
   int fPollTimeoutMS  {0};
   int fSplitMethod    {0};

   chmap::ChannelMap* fChannelMap {nullptr}; // FilterTimeFrameSliceABCのコンストラクタでは初期化されていないため、参照ではなくポインタで保持するとよい(と恩師が言っていました。)
   chmap::ChannelMapDirect* fChannelMapDirect {nullptr};

   //==============================
   // check for kldc time offset
   #if dev_kldc_time_offset_check
   std::ofstream outFile_kldc1_U; // init in cxx
   std::ofstream outFile_kldc1_Up; // init in cxx
   std::ofstream outFile_kldc1_Vp; // init in cxx
   std::ofstream outFile_kldc1_V; // init in cxx
   std::ofstream outFile_kldc2_U; // init in cxx
   std::ofstream outFile_kldc2_Up; // init in cxx
   std::ofstream outFile_kldc2_Vp; // init in cxx
   std::ofstream outFile_kldc2_V; // init in cxx
   #endif

   #if dev_fileout_multiplicity_filter_speedtest
   std::ofstream outFile_multiplicity_filter_speedtest; // init in cxx
   #endif

   #if dev_fileout_multiplicity_filter_speedtest_CondRun
   std::ofstream outFile_multiplicity_filter_speedtest_CondRun; // init in cxx
   #endif

   #if dev_fileout_multiplicity_filter_reduction_ratio
   std::ofstream outFile_multiplicity_filter_reduction_ratio; // init in cxx
   #endif
   //==============================
   // std::string fLogLevelStr;
   // chmap::LogLevel fLogLevel; // kDEBUG, kINFO, kWARNING, kERROR
};


#endif  // NESTDAQ_FILTERTIMEFRAMESLICEABC_H
