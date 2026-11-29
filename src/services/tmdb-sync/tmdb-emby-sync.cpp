#include "tmdb-emby-sync.h"

#include "services/service-utils.h"

#include <warp/api/api-emby.h>
#include <warp/api/api-manager.h>
#include <warp/log/log-utils.h>

#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace loomis
{
   namespace
   {
      std::vector<std::string> ResolveEmbyItemIds(
         warp::EmbyApi& embyApi,
         const std::vector<int64_t>& tmdbIds)
      {
         std::vector<std::string> tmdbIdStrings;
         tmdbIdStrings.reserve(tmdbIds.size());
         for (const auto tmdbId : tmdbIds)
            tmdbIdStrings.emplace_back(std::to_string(tmdbId));

         std::vector<std::string_view> tmdbIdViews;
         tmdbIdViews.reserve(tmdbIdStrings.size());
         for (const auto& idStr : tmdbIdStrings)
            tmdbIdViews.emplace_back(idStr);

         const auto embyItems = embyApi.GetItemsByTmdbIds(tmdbIdViews);

         std::unordered_map<std::string_view, std::string_view> movieItemIds;
         movieItemIds.reserve(embyItems.size());
         for (const auto& embyItem : embyItems)
         {
            if (embyItem.type == "Movie" && embyItem.tmdbId)
               movieItemIds.try_emplace(*embyItem.tmdbId, embyItem.id);
         }

         std::unordered_set<std::string_view> seenEmbyItemIds;
         seenEmbyItemIds.reserve(tmdbIdViews.size());
         std::vector<std::string> itemIds;
         itemIds.reserve(tmdbIds.size());
         for (const auto tmdbIdView : tmdbIdViews)
         {
            if (auto matchingItem = movieItemIds.find(tmdbIdView);
                matchingItem != movieItemIds.end())
            {
               if (seenEmbyItemIds.emplace(matchingItem->second).second)
                  itemIds.emplace_back(matchingItem->second);
            }
         }
         return itemIds;
      }
   } // namespace

   TmdbEmbySync::TmdbEmbySync(
      std::shared_ptr<warp::ApiManager> apiManager,
      bool dryRun,
      ServiceLogger logger)
      : apiManager_(std::move(apiManager))
      , playlistSync_(dryRun, logger)
      , logger_(logger)
      , dryRunText_(GetDryRunText(dryRun))
   {
   }

   std::vector<TmdbSyncLogEntry> TmdbEmbySync::Sync(
      const TmdbPlaylistConfig& config,
      const std::vector<int64_t>& tmdbIds)
   {
      std::vector<TmdbSyncLogEntry> syncLogEntries;
      if (!apiManager_)
      {
         logger_.LogError("{}API manager is unavailable.", dryRunText_);
         return syncLogEntries;
      }

      for (const auto& serverConfig : config.embyServers)
      {
         auto* embyApi = apiManager_->GetEmbyApi(serverConfig.name);
         if (!embyApi)
         {
            logger_.LogWarning(
               "{}No Emby API found for {}. Skipping playlist sync.",
               dryRunText_,
               warp::GetTag("server_name", serverConfig.name));
            continue;
         }

         if (!embyApi->GetValid())
         {
            logger_.LogWarning(
               "{}{} is unavailable. Skipping playlist sync.",
               dryRunText_,
               embyApi->GetPrettyName());
            continue;
         }

         auto itemIds = ResolveEmbyItemIds(*embyApi, tmdbIds);
         if (itemIds.empty())
         {
            logger_.LogWarning(
               "{}No TMDB items from {} were found on {}. Skipping playlist sync.",
               dryRunText_,
               warp::GetTag("playlist", config.name),
               embyApi->GetPrettyName());
            continue;
         }

         if (config.maxItems && itemIds.size() > *config.maxItems)
            itemIds.resize(*config.maxItems);

         if (auto stats = playlistSync_.Sync(*embyApi, config.name, itemIds))
            syncLogEntries.emplace_back(
               TmdbSyncLogEntry{
                  .destination = std::string(embyApi->GetPrettyName()),
                  .stats = *stats});
      }

      return syncLogEntries;
   }
} // namespace loomis
