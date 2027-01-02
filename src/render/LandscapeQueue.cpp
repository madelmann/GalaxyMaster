// library includes
#include <algorithm>
#include <chrono>
#include <utility>

// project includes
#include "render/LandscapeQueue.hpp"

namespace gm
{

    LandscapeQueue::LandscapeQueue( TextureLoader loader )
    : mLoader( std::move( loader ) )
    , mThread( [ this ] { work(); } )
    {
    }

    LandscapeQueue::~LandscapeQueue()
    {
        {
            const std::lock_guard lock( mMutex );
            mIsStopping = true;
        }
        mOrdered.notify_all();
        mThread.join();
    }

    void LandscapeQueue::add( Order order )
    {
        {
            const std::lock_guard lock( mMutex );
            const auto            waiting = mOrders.find( order.mKey );
            if( waiting != mOrders.end() )
                waiting->second.mUrgency = order.mUrgency;
            else if( !isKnown( order.mKey ) )
                mOrders.emplace( order.mKey, std::move( order ) );
        }
        mOrdered.notify_one();
    }

    void LandscapeQueue::clear()
    {
        const std::lock_guard lock( mMutex );
        mOrders.clear();
        mResults.clear();
        mIsCurrentDropped = mCurrent.has_value();
    }

    bool LandscapeQueue::contains( std::uint64_t key ) const
    {
        const std::lock_guard lock( mMutex );
        return isKnown( key );
    }

    bool LandscapeQueue::isKnown( std::uint64_t key ) const
    {
        return mOrders.contains( key ) || ( mCurrent == key && !mIsCurrentDropped ) || isReady( key );
    }

    bool LandscapeQueue::isReady( std::uint64_t key ) const
    {
        return std::ranges::any_of( mResults, [ key ]( const Result& result ) { return result.mKey == key; } );
    }

    std::optional<LandscapeQueue::Result> LandscapeQueue::take()
    {
        const std::lock_guard lock( mMutex );
        if( mResults.empty() )
            return std::nullopt;
        Result result = std::move( mResults.front() );
        mResults.erase( mResults.begin() );
        return result;
    }

    bool LandscapeQueue::waitFor( std::uint64_t key, const std::function<void()>& whileWaiting )
    {
        constexpr std::chrono::milliseconds kPause{ 20 };

        std::unique_lock lock( mMutex );
        if( !isKnown( key ) )
            return false;
        mIsHurried = true;
        while( !mFinished.wait_for( lock, kPause, [ this, key ] { return isReady( key ); } ) )
        {
            if( !whileWaiting )
                continue;
            lock.unlock();
            whileWaiting();
            lock.lock();
        }
        mIsHurried = false;
        return true;
    }

    void LandscapeQueue::work()
    {
        std::unique_lock lock( mMutex );
        while( true )
        {
            mOrdered.wait( lock, [ this ] { return mIsStopping || !mOrders.empty(); } );
            if( mIsStopping )
                return;
            const auto  next  = std::ranges::min_element( mOrders, {}, []( const auto& entry ) { return entry.second.mUrgency; } );
            const Order order = std::move( next->second );
            mOrders.erase( next );
            mCurrent          = order.mKey;
            mIsCurrentDropped = false;

            // Half of the cores, so that the match stays smooth meanwhile.
            const int cores   = std::max( static_cast<int>( std::thread::hardware_concurrency() ), 1 );
            const int threads = mIsHurried ? cores : std::max( cores / 2, 1 );
            lock.unlock();
            Result result{ order.mKey, {}, {}, {}, {}, {} };
            result.mFull             = renderLandscape( order.mMap, order.mType, mLoader( order.mType ),
                                                        static_cast<std::uint32_t>( order.mKey % 99991 ), threads );
            result.mReduced          = reducedPicture( result.mFull );
            result.mMountains        = mountainSheet( result.mFull, order.mMap.mSize );
            result.mReducedMountains = reducedPicture( result.mMountains.mPicture );
            premultiply( result.mMountains.mPicture );
            premultiply( result.mReducedMountains );
            result.mLiquids = liquidGrid( result.mFull );
            lock.lock();

            mCurrent.reset();
            if( !mIsCurrentDropped )
                mResults.push_back( std::move( result ) );
            mFinished.notify_all();
        }
    }

} // namespace gm
