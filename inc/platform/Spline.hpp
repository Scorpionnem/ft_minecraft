//
// Created by bvasseur on 4/27/26.
//

#ifndef VOXEL_RPG_BEZIER_HPP
# define VOXEL_RPG_BEZIER_HPP

class Mesh;
class Spline;

# include <unordered_map>
# include <vector>
# include <sstream>
# include <random>
# include <functional>
# include <algorithm>

# include "math/math.hpp"
# include "colors.hpp"

struct SplineOutput {
	float			u;
	unsigned int	intPart;
	float			t;
	vec3f			pos;
	vec3f			velocity;
	vec3f			dir;
	vec3f			normal;
	vec3f			acceleration;
	vec3f			jerk;
};

class Spline {
public:
	// static Shader		_shader;

	enum SplineType {
		LINEAR,
		BEZIER,
		HERMITE,
		// CARDINAL,
		CATMULL,
		BSPLINE
	};

	Spline();
	Spline(SplineType type, const std::vector<vec3f>& vertices);
	Spline(const Spline &other);
	Spline& operator==(const Spline &other);
	~Spline();

/*
 * Compiles the data that was fed to it via the methods and throws if it fails.
 *
 * @throw if the number of points is invalid for the selected spline type.
 */
	void	compile();
	short	overflowAmount() const; //* Tells if the number of vertices is invalid for the current spline type


/*
* Returns the spline state (pos, velocity, dir, ...) at u where 0 < u < n(curves)
*
* @param u, the position on the curve between 0 && n where n is the number of curves. e.g. u=0.75 -> 75% of curve 0,
* u=2.25 -> 25% of curve 2. u will be clamped to 0-n.
* @returns the state of the spline: u, intPart, t (frac part of u), pos, velocity, dir, normal, acceleration, jerk.
* @throw if the spline wasn't compiled before calling.
*/
	[[nodiscard]] SplineOutput	getPoint(float u);

/*
* Prints the spline at u on the terminal.
*
* @param u, the position on the curve between 0 && n where n is the number of curves. e.g. u=0.75 -> 75% of curve 0,
* u=2.25 -> 25% of curve 2. u will be clamped to 0-n.
* @param clear, should previous content be cleared?
* @param lineType symbols to change how the spline is printed. They can be :
* "U" for the point on the curve itself at u.
* "C" for the curve.
* "F" for the entire curve at all time, C required (not adding it gradually).
* "P" for control points.
* "L" for control points lines (BEZIER && HERMITE).
* "I" for the levels of interpolation lines of bezier (BEZIER).
* "V" for the velocity of the vector.
* "N" for the normal of the vector.
* "A" for the acceleration of the vector.
* "J" for the Jerk of the vector.
*/
	void	printTerm(float u, bool clear = true, const std::string& lineType = "UCFPL");
	void	printVerticesPos() const; //* Prints all the vertices in the format expected by addVertex.

	void	addVertex(const vec3f &pos); //* Adds a vertex to the list, you will need to recompile.
	void	addVertex(const std::vector<vec3f> &pos); //* Adds a list of vertex to the list, you will need to recompile.
/*
* Adds a list of vertex to the list inputted as a string following a specific format. You will need to recompile.
* Expects a string of the form "x1,y1,z1|x2,y2,z2|..." where | separates vertices and `,' separates components of a vertex
*
* @param str
*/
	void	addVertex(std::string &str);
	void	randomiseVertices(std::default_random_engine& rng, const vec3f& min, const vec3f& max);

	void	setPoint(int index, const vec3f &pos); //* Modifies a vertex already in the spline
	void	setMinMax(const vec3f &min, const vec3f &max);
	void	setOrigin(const vec3f &origin) { _origin = origin; }
	void	setType(SplineType type);
	// void	setShowPreview(const bool show) { _showPreview = show; }

	std::vector<vec3f>&	getVertices()			{ return _vertices; }
	unsigned int		getNbCurves() const		{ return _nbCurves; }
	bool				isCompiled() const		{ return _compiled; }
	vec3f				getMin() const			{ return _min; }
	vec3f				getMax() const			{ return _max; }

	// void				computePreview();
	// void				renderPreview(const Camera& camera);
	// void				destroyPreview();

private:
	void			_updateMinMaxPos(const vec3f &pos);

	static float	_distToLine(const vec3f &pos, const vec3f &start, const vec3f &end);

	static std::unordered_map<SplineType, mat4f>	_allCharacteristics;

	SplineType				_type;
	mat4f					_characteristic;
	std::vector<vec3f>		_vertices;
	std::array<vec3f, 2>	_catmullTangents; // only used for catmull, stores the tangents at the start and end of the curve
	unsigned int			_nbCurves;
	vec3f					_origin;
	vec3f					_min;
	vec3f					_max;
	bool					_compiled;
	unsigned int			_pointsPerCurve;
	unsigned short			_offset; // offset for points beyond the first curve (e.g. for BEZIER, the first curve uses vertices 0-3, the second curve uses vertices 3-6, etc.)

	// bool				_showPreview;
	// VAO					_vao;
	// GLuint				_VBO = 0;
	// std::vector<vec4f>	_renderVertices;
};

#endif //VOXEL_RPG_BEZIER_HPP
