/*
メッセージを後ろから読む効率的なParseMessagesの検証(2025/11/08から)
*/

#include "FilterTimeFrameSliceABC.h"
#include "utility/MessageUtil.h"
#include "UnpackTdc.h"

bool FilterTimeFrameSliceABC::ParseMessages(FairMQParts& inParts)
{

   // parse all the messages 
   int stfIdx = 0; // array index for stf
   int hbfIdx = 0; // array index for hbf
   int fltIdx = 0; // array index for flt
   TTF *timeFrame = nullptr;
   Header<struct TimeFrame::Header> tfh;
   Header<struct Filter::Header> lfh;
   Header<struct Filter::TrgTimeHeader> tth;
   for (uint32_t i = 0, n = inParts.Size(); i < n; ++i) {
      auto& part = inParts[i];
      char* dataptr = reinterpret_cast<char*>(part.GetData());
      uint64_t nw = part.GetSize();
      char* dataend = dataptr + nw;
      
      while (dataptr < dataend) {
         auto magic = *reinterpret_cast<uint64_t*>(dataptr);
         if (magic == TimeFrame::MAGIC) {
            // add new timeframe
            fTFs.resize(fTFs.size()+1);
            timeFrame = &(fTFs[fTFs.size() -1]);
            timeFrame->SetHeader(dataptr);
            stfIdx = -1; // reset stf index
            auto ns = timeFrame->GetHeader()->numSource;
            if (timeFrame->size() < ns) {
               timeFrame->resize(ns);
               for (decltype(ns) is = 0; is < ns; ++is) {
                  if ((*timeFrame)[is] == nullptr) {
                     (*timeFrame)[is] = new TSTF;
                  }
               }
            }
            dataptr += timeFrame->GetHeader()->hLength;
         } else if (magic == Filter::MAGIC) {
            // do nothing
            lfh.SetHeader(dataptr);
            dataptr += lfh.GetHeader()->hLength;
#if 0         
            fLF.SetHeader(part.GetData());
            auto nm = fLF.GetHeader()->numMessages - 1;
            if (fLF.size() < nm) {
               fLF.resize(nm);
               for (decltype(nm) im = 0; im < nm; ++im) {
                  if (fLF[im] == nullptr) fLF[im] = new TTT;
               }
            }
#endif            
         } else if (magic == Filter::TDC_MAGIC) {
            // to nothing
            tth.SetHeader(dataptr);
            dataptr += tth.GetHeader()->length;
#if 0               
            auto& tdcf = *(fLF[fltIdx]);
            tdcf.Set(part.GetData());
            fltIdx++;
#endif         
         } else if (magic == SubTimeFrame::MAGIC) {
            hbfIdx = 0; // reset hbf index
            stfIdx ++;
            auto& stf = *((*timeFrame)[stfIdx]);
            stf.SetHeader(dataptr);
            dataptr += stf.GetHeader()->hLength;
         } else if (magic == HeartbeatFrame::MAGIC) {
            auto& stf = *((*timeFrame)[stfIdx]);
            if (stf.size() < hbfIdx+1) {
               stf.push_back(new THBF);
            }
            auto& hbf = *((*timeFrame)[stfIdx]->at(hbfIdx));
            hbf.Set(dataptr);
            hbfIdx++;
            dataptr += hbf.GetHeader()->length;
         } else {
            //LOG(info) << "Error with magic" << std::hex << magic;
            return false;
         }
      }
   }
   return true;
}