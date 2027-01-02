#pragma once

// library includes
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>

// project includes
#include "render/Landscape.hpp"
#include "render/LiquidMotion.hpp"
#include "render/MountainSheet.hpp"

namespace gm
{

    // Computes the pictures of planet surfaces in the background, one after the other.
    class LandscapeQueue
    {
     public:
        using TextureLoader = std::function<LandscapeTextures( PlanetType )>;

        struct Order
        {
            std::uint64_t mKey{ 0 };
            PlanetMap     mMap;
            PlanetType    mType{ PlanetType::Thea };
            double        mUrgency{ 0.0 }; // Smaller comes first.
        };

        struct Result
        {
            std::uint64_t    mKey{ 0 };
            LandscapePicture mFull;
            LandscapePicture mReduced;
            MountainSheet    mMountains; // Its picture is premultiplied, like the reduced one.
            LandscapePicture mReducedMountains;
            LiquidGrid       mLiquids;
        };

        explicit LandscapeQueue( TextureLoader loader );
        LandscapeQueue( const LandscapeQueue& )            = delete;
        LandscapeQueue& operator=( const LandscapeQueue& ) = delete;
        // Waits for the picture that is being computed, but for no other.
        ~LandscapeQueue();

        // Adds an order, or changes how urgent it is if it is still waiting.
        void add( Order order );
        // Whether this order is waiting, being computed or ready to be taken.
        bool contains( std::uint64_t key ) const;
        // Drops all waiting orders and all results nobody took.
        void clear();
        // A finished picture, if there is one. Meant for once per frame, because each one
        // has to be copied to the graphics card.
        std::optional<Result> take();
        // Waits until this picture is finished; it can be taken then. False if nobody ordered it.
        // Meanwhile it calls this again and again, so that the program keeps answering.
        bool waitFor( std::uint64_t key, const std::function<void()>& whileWaiting = {} );

     private:
        bool isKnown( std::uint64_t key ) const;
        bool isReady( std::uint64_t key ) const;
        void work();

        std::condition_variable        mFinished;
        bool                           mIsHurried{ false }; // Somebody waits; use all processor cores.
        bool                           mIsStopping{ false };
        TextureLoader                  mLoader;
        mutable std::mutex             mMutex;
        std::optional<std::uint64_t>   mCurrent;
        bool                           mIsCurrentDropped{ false };
        std::condition_variable        mOrdered;
        std::map<std::uint64_t, Order> mOrders;
        std::vector<Result>            mResults;
        std::thread                    mThread; // Last, because it uses all others.
    };

} // namespace gm
