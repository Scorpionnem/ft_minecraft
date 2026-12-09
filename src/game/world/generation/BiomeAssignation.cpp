//
// Created by bvasseur on 12/9/26.
//

# include "game/world/generation/BiomeAssignation.hpp"

std::unordered_map<vec2i32, std::shared_ptr<ABiomeType>>	BiomeAssignation::_biomeMap;

std::array<std::shared_ptr<ABiomeType>, 10> biomeList = {
	std::make_shared<Plains>(),
	std::make_shared<Forest>(),
	std::make_shared<Jungle>(),
	std::make_shared<Desert>(),
	std::make_shared<Mesa>(),
	std::make_shared<Mountain>(),
	std::make_shared<Ocean>(),
	std::make_shared<DeepOcean>(),
	std::make_shared<Taiga>(),
	std::make_shared<River>(),
	// std::make_shared<SandBeach>(),
	// std::make_shared<RedSandBeach>(),
	// std::make_shared<GravelBeach>(),
};

/* ==================== METHODS ==================== */

std::vector<std::pair<std::shared_ptr<ABiomeType>, double>> BiomeAssignation::sampleBiomes(const vec2d& pos) {
	std::unordered_map<std::shared_ptr<ABiomeType>, double> biomesMap; // to avoid duplicates
	std::vector<std::pair<std::shared_ptr<ABiomeType>, double>> possibleBiomesList; // same but as a list to then sort them by distance
	std::vector<CellInfo> neighborsCells;
	neighborsCells.reserve(_neighborOffsets.size());

	const vec2d newPos = _worley.warp(pos / _zoom);
	const vec2i32 cellPos = floor(newPos);

	for (const vec2i32& neighborOffset : _neighborOffsets) {
		const vec2i32	neighborPos	= cellPos + neighborOffset;
		const vec2d		cPos		= _worley.cellPoint(vec2i32(neighborPos));
		const double	dist		= vec2d::dot(newPos - cPos, newPos - cPos);
		const auto		closeBiome	= _getBiomeType(neighborPos);

		neighborsCells.push_back({neighborPos, cPos, closeBiome});
		if (closeBiome && (biomesMap.find(closeBiome) == biomesMap.end() || biomesMap[closeBiome] > dist))
			biomesMap[closeBiome] = dist;
	}

	for (const auto& [b, dist] : biomesMap)
		possibleBiomesList.push_back({b, dist});
	_transformToPercentage(possibleBiomesList);

	const Borders borders = _bordersAux(biomesMap);
	_handleDeepOceans(_depthFactor(borders), possibleBiomesList); // split the ocean's share between Ocean and DeepOcean
	_handleBeaches(possibleBiomesList, _beachFactor(borders), borders.nearestOther);	// split the coast's share between Ocean, Land and Beach
	_handleRivers(_riverFactor(newPos, neighborsCells), possibleBiomesList);	// Places the rivers on the terrain
	// _removeBiomeThreshold(possibleBiomesList);

	return possibleBiomesList;
}

void	BiomeAssignation::printTerm(const vec2d& size, const vec2d& offset, const std::string& type) {
	_zoom = 3.75; // the bigger the more zoomed in
	_sharpness = 5.; // The lower the blurriest
	_k = 3;
	std::string str;
	const std::function<vec3i(vec2d)> getColor = [&](const vec2d &pos) -> vec3i {
		// if (std::fmod(pos.x() , 1.) < 0.00001 || std::fmod(pos.y() , 1.) < 0.00001 )
		// return vec3i(255, 0, 0);
		if (!type.compare("temperature"))
			return vec3i(std::abs(_temperature.sample_fbm(pos, 0.04 / _zoom, 3)) * 255);
		if (!type.compare("humidity"))
			return vec3i(std::abs(_humidity.sample_fbm(pos, 0.04 / _zoom, 3)) * 255);
		auto biomes = sampleBiomes(pos);
		vec3d total = 0;
		for (const auto& [b, percentage] : biomes) {
			PRINT b->getName() << ", " << percentage ENDL;
			total += b->getTermColor() * percentage;
		}
		PRINT "" ENDL;
		return (total);
	};

	for (double y = offset.y(); y < offset.y() + size.y(); y += 0.0625) { // 2/32
		for (double x = offset.x(); x < offset.x() + size.x(); x += 0.03125) { // 1/32
			vec3i color = getColor({x, y});
			str += RGB_BG + RGB_CODE_VEC(color);
			color = getColor({x, y + 0.03125});
			str += RGB_FG + RGB_CODE_VEC(color) + DBLOCK;
		}
		str += RESET "\n";
	}
	// str = "\033[" + std::to_string(size.y()) + "A\033[H" + str;
	PRINT str << RESET;
	for (auto& biome: biomeList)
		PRINT biome->getName() << ": [" RESET << (RGB_BG + RGB_CODE_VEC(vec3u8(biome->getTermColor()))) << " " RESET "]; ";
	PRINT "" ENDL;
}


/* ==================== PRIVATE METHODS ==================== */


// * Returns what is the biome at this cell pos
std::shared_ptr<ABiomeType> BiomeAssignation::_getBiomeType(const vec2i32& pos) {
	if (_biomeMap.find(pos) != _biomeMap.end()) return _biomeMap[pos];

	double temp	= _temperature.sample_turbulence_fbm(pos, 0.04 / _zoom, 3);
	double hum	= _humidity.sample_turbulence_fbm(pos, 0.04 / _zoom, 3);

	std::vector<std::shared_ptr<ABiomeType>> possibleBiomes;
	for (auto& biome: biomeList)
		if (biome->isValid(temp, hum))
			possibleBiomes.push_back(biome);

	u32 randomValue	= Noise::rand1dTo1d(temp / hum, hum * temp) * possibleBiomes.size();
	_biomeMap[pos]	= possibleBiomes[randomValue];
	return _biomeMap[pos];
}

// * Transforms the distances into percentages, summing up to 100% (1.0).
void BiomeAssignation::_transformToPercentage(std::vector<std::pair<std::shared_ptr<ABiomeType>, double>>& biomes) {
	double sumWeights = 0.;

	std::sort(biomes.begin(), biomes.end(), [](const auto& a, const auto& b) { return (a.second < b.second); });
	if (_k < (short)biomes.size())
		biomes.erase(biomes.begin() + _k, biomes.end());
	for (auto& [b, dist] : biomes) { // get the weights of each close biome
		const double weight = (dist < 1e-9) ? 1. : 1. / std::pow(dist, _sharpness);
		dist = weight;
		sumWeights += weight;
	}
	for (auto& [b, percentage] : biomes)
		percentage /= sumWeights;
}

// * Removes biomes under the SMALLEST_PERCENTAGE_BIOME_ACCEPTANCE and redistributes the destroyed values to other nearby biomes.
void BiomeAssignation::_removeBiomeThreshold(std::vector<std::pair<std::shared_ptr<ABiomeType>, double>> &biomes) {
	double erasedPercentages = 0;
	std::erase_if(biomes, [&](auto& pair) { // transforms to percentage and erases below threshold
		const double& percentage = pair.second;
		if (percentage >= SMALLEST_PERCENTAGE_BIOME_ACCEPTANCE) return false;
		erasedPercentages += percentage;
		return true;
	});

	erasedPercentages /= biomes.size();
	for (auto& [b, percentage]: biomes) // redistributes erased percentages between remaining biomes
		percentage += erasedPercentages;
}

static double smoothstep(double e0, double e1, double x) {
	const double t = std::clamp((x - e0) / (e1 - e0), 0., 1.);
	return t * t * (3. - 2. * t);
}

// * Used for depth and beach factor to avoid duplicate code.
Borders BiomeAssignation::_bordersAux(const std::unordered_map<std::shared_ptr<ABiomeType>, double>& biomesMap) const {
	Borders res;
	for (const auto& [b, dist] : biomesMap) {
		const double root = std::sqrt(dist);
		if (b->isWater()) res.rOcean = root;
		else if (root < res.rOther) { res.rOther = root; res.nearestOther = b; }
	}
	return res;
}

// * 0 = on an ocean border, 1 = deep inside the ocean
// * Pass the result of _bordersAux to this function
double BiomeAssignation::_depthFactor(const Borders& borders) const {
	if (borders.rOcean < 0.) return 0.;                          // no ocean nearby
	if (std::isinf(borders.rOther)) return 1.;                   // nothing but ocean around
	return smoothstep(_deepStart, _deepEnd, (borders.rOther - borders.rOcean) * 0.8);
}

// * 1 = exactly on an ocean/land border, 0 = far from any
// * Pass the result of _bordersAux to this function
double BiomeAssignation::_beachFactor(const Borders& borders) const {
	if (borders.rOcean < 0. || std::isinf(borders.rOther)) return 0.;   // need both an ocean and a land biome nearby
	const double s = (borders.rOcean - borders.rOther) * 0.5;           // >0 land side, <0 ocean side
	return s >= 0.
		? 1. - smoothstep(0., _beachLandWidth,  s)
		: 1. - smoothstep(0., _beachWaterWidth, -s);
}

double BiomeAssignation::_riverFactor(const vec2d& pos, const std::vector<CellInfo>& neighborsCells) const {
	const double reach = std::clamp(_riverSeaReach, 0., 0.5);
	double best = 0.;

	for (const CellInfo& oceanCells : neighborsCells) {
		if (!oceanCells.biome || !oceanCells.biome->isWater()) continue;
		for (const CellInfo& landCells : neighborsCells) {
			if (!landCells.biome || landCells.biome->isWater()) continue;
			if (std::abs(landCells.pos.x() - oceanCells.pos.x()) > 1 || std::abs(landCells.pos.y() - oceanCells.pos.y()) > 1) continue;

			// segment goes from the land point (t=0), through the coast (t=0.5), into the sea (t=0.5+reach)
			const vec2d a = landCells.point;
			const vec2d ab = oceanCells.point - landCells.point;
			const double len2 = vec2d::dot(ab, ab);
			if (len2 < 1e-12) continue;

			const double tEnd = 0.5 + reach;
			const double t = std::clamp(vec2d::dot(pos - a, ab) / len2, 0., tEnd);
			const vec2d closest = a + ab * t;
			const double dist = std::sqrt(vec2d::dot(pos - closest, pos - closest));

			// full strength on land, fading out progressively once past the coast
			const double along = (reach > 1e-9) ? 1. - smoothstep(0.5, tEnd, t) : 1.;
			const double core = 1. - smoothstep(_riverWidth * _riverFade, _riverWidth, dist);

			best = std::max(best, core * along);
		}
	}
	return best;
}

// * Places the deep oceans on the map.
void BiomeAssignation::_handleDeepOceans(const double& depth, std::vector<std::pair<std::shared_ptr<ABiomeType>, double>>& possibleBiomesList) const {
	if (depth <= 0.) return;
	auto it = std::find_if(possibleBiomesList.begin(), possibleBiomesList.end(),
		[](const auto& p) { return p.first->isWater(); }); // get the ocean in the possible biomes
	if (it == possibleBiomesList.end()) return;

	const double deepShare = it->second * depth;
	it->second -= deepShare;
	if (deepShare > 0.)
		possibleBiomesList.push_back({biomeList[7], deepShare});
}

// * Places the beaches on the map based on the nearest biome.
void BiomeAssignation::_handleBeaches(std::vector<std::pair<std::shared_ptr<ABiomeType>, double>>& biomes,
									double beach, const std::shared_ptr<ABiomeType>& nearestLand) const {
	if (beach <= 0.) return;

	std::array<double, 4> share{};   // land percentage per beach kind
	double landTotal = 0.;
	for (const auto& [b, p] : biomes) {
		if (b->isWater()) continue;
		share[static_cast<size_t>(b->beachKind())] += p;
		landTotal += p;
	}
	if (landTotal <= 0.) {           // land biomes were cut from the list: use the nearest one
		if (!nearestLand) return;
		share[static_cast<size_t>(nearestLand->beachKind())] = 1.;
		landTotal = 1.;
	}

	const double beachable = share[1] + share[2] + share[3];   // everything except None
	if (beachable <= 0.) return;

	// land biomes without a beach (None) reduce the beach strength instead of turning into sand
	const double effective = beach * beachable / landTotal;

	for (auto& [b, p] : biomes)
		p *= (1. - effective);
	for (size_t k = 1; k < _beaches.size(); ++k)
		if (share[k] > 0.)
			biomes.push_back({_beaches[k], effective * share[k] / beachable});
}

// * Places the rivers on the map.
void BiomeAssignation::_handleRivers(const double &river,
		std::vector<std::pair<std::shared_ptr<ABiomeType>, double>>& possibleBiomesList) const {
	if (river <= 0.) return;

	for (auto& [b, percentage] : possibleBiomesList)
		percentage *= (1. - river);
	possibleBiomesList.push_back({biomeList[9], river});
}
