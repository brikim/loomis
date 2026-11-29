#include "tmdb-discover-source.h"

#include <string_view>
#include <utility>

namespace loomis
{
   namespace
   {
      constexpr std::string_view DISCOVER_MOVIE_ENDPOINT{"/discover/movie"};
      constexpr std::string_view DEFAULT_SORT{"popularity.desc"};
   } // namespace

   TmdbDiscoverSource::TmdbDiscoverSource(TmdbPlaylistDiscoverConfig discover, std::string originalLanguage)
      : discover_(std::move(discover))
      , originalLanguage_(std::move(originalLanguage))
   {
   }

   std::optional<std::vector<int64_t>> TmdbDiscoverSource::Fetch(
      TmdbClient& client,
      std::size_t maxItems) const
   {
      const std::string_view sortBy = !discover_.sortBy.empty()
         ? std::string_view(discover_.sortBy)
         : DEFAULT_SORT;

      TmdbQueryParams params{{"sort_by", sortBy}};
      if (!discover_.withKeywords.empty())
         params.emplace_back("with_keywords", discover_.withKeywords);
      if (!discover_.withoutKeywords.empty())
         params.emplace_back("without_keywords", discover_.withoutKeywords);
      if (!discover_.voteAverageGte.empty())
         params.emplace_back("vote_average.gte", discover_.voteAverageGte);
      if (!discover_.voteAverageLte.empty())
         params.emplace_back("vote_average.lte", discover_.voteAverageLte);
      if (!discover_.voteCountGte.empty())
         params.emplace_back("vote_count.gte", discover_.voteCountGte);
      if (!discover_.voteCountLte.empty())
         params.emplace_back("vote_count.lte", discover_.voteCountLte);
      if (!originalLanguage_.empty())
         params.emplace_back("with_original_language", originalLanguage_);

      return client.GetMediaItems(
         DISCOVER_MOVIE_ENDPOINT,
         maxItems,
         params,
         discover_.randomizeSearch,
         discover_.randomizeOrder);
   }
} // namespace loomis
