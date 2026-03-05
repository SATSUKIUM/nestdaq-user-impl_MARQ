/**
 * @file FilterTimeFrameSliceBySomething.h
 * @brief Abstract base class for filtering time frame slice
 * @date Created : 2024-05-04 12:27:57 JST
 *       Last Modified : 2024-05-23 07:16:28 JST
 *
 * @author Shinsuke OTA <ota@rcnp.osaka-u.ac.jp>
 *
 */


#ifndef NESTDAQ_TIMEFRAMESLICERBYNOTHING_H
#define NESTDAQ_TIMEFRAMESLICERBYNOTHING_H

#include "fairmq/Device.h"
#include "KTimer.cxx"
#include "SubTimeFrameHeader.h"
#include "TimeFrameHeader.h"
#include "FilterHeader.h"
#include "HeartbeatFrameHeader.h"
#include "FrameContainer.h"
#include "FilterTimeFrameSliceABC.h"

namespace nestdaq {
   class FilterTimeFrameSliceByNothing;
}


class nestdaq::FilterTimeFrameSliceByNothing : public nestdaq::FilterTimeFrameSliceABC {
public:
   FilterTimeFrameSliceByNothing();
   virtual ~FilterTimeFrameSliceByNothing() override = default;

   virtual bool ProcessSlice(TTF& ) override;
   std::map<int, std::vector<int>> GeoIDs;//チャンネルマップ(Geo=Ipアドレス)
};


#endif  // NESTDAQ_TIMEFRAMESLICERBYNOTHING_H
