/**
 * @file FilterTimeFrameSliceBySomething.h
 * @brief Abstract base class for filtering time frame slice
 * @date Created : 2024-05-04 12:27:57 JST
 *       Last Modified : 2024-05-23 07:16:28 JST
 *
 * @author Shinsuke OTA <ota@rcnp.osaka-u.ac.jp>
 *
 */


#ifndef NESTDAQ_TIMEFRAMESLICEBYMULTIPLICITY_H
#define NESTDAQ_TIMEFRAMESLICEBYMULTIPLICITY_H

#include "fairmq/Device.h"
#include "KTimer.cxx"
#include "SubTimeFrameHeader.h"
#include "TimeFrameHeader.h"
#include "FilterHeader.h"
#include "HeartbeatFrameHeader.h"
#include "FrameContainer.h"
#include "FilterTimeFrameSliceABC.h"

namespace nestdaq {
   class FilterTimeFrameSliceByMultiplicity;
}


class nestdaq::FilterTimeFrameSliceByMultiplicity : public nestdaq::FilterTimeFrameSliceABC {
public:
   FilterTimeFrameSliceByMultiplicity();
   virtual ~FilterTimeFrameSliceByMultiplicity() override = default;

   virtual bool ProcessSlice(TTF& ) override;
   struct Cluster{ // user-defined struct to store cluster info
        uint32_t sizeCluster = 0;
        std::vector<std::tuple<uint8_t, uint32_t>> hits;
   };
   std::vector<Cluster> findClusters(const bool isExistHit[256], const uint32_t firstHit[256], int minClusterSize);
   void printClusters(const std::vector<Cluster>& clusters);
};


#endif  // NESTDAQ_TIMEFRAMESLICEBYMULTIPLICITY_H
