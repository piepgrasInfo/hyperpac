// SphericalDelaunyTriangulation and MaglineTriangulation: a Delaunay triangulation of points on a sphere - built by
// insertion (Bowyer-Watson) or through Triangle on a stereographic projection, subdivided, exported as GL objects - and
// for field lines the flux and the solar wind over it. Characterization first, against the code as it was
// (refactor/units/src/delaunayTriangulationSpherical/plan.md).

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "src/delaunayTriangulationSpherical.h"
#include "src/DMagline.h"
#include "engine/hcConstants.h"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <unistd.h>
#include <vector>
#include <algorithm>

namespace {

#if defined(__SANITIZE_ADDRESS__)
constexpr bool sanitized = true;
#else
constexpr bool sanitized = false;
#endif

double dot(const Vec3D &a, const Vec3D &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

Vec3D cross(const Vec3D &a, const Vec3D &b)
{
	return Vec3D(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
}

std::string quietly(const std::function<void()> &f)
{
	testing::internal::CaptureStdout();
	f();
	return testing::internal::GetCapturedStdout();
}

// n x n points on a patch around (pi/2, 0), jittered a little, a fixed seed
void patch(hcSetStorage<DelPoint> &storage, int n, double r = r_sol)
{
	srand(7);
	for (int i = 0; i < n; ++i)
		for (int j = 0; j < n; ++j)
		{
			const double t = 1.4 + 0.2 * i / (n - 1) + 0.002 * (rand() % 100) / 100.0;
			const double p = -0.1 + 0.2 * j / (n - 1) + 0.002 * (rand() % 100) / 100.0;
			storage.appendElement(*std::make_unique<DelPoint>(Vec3D(r, t, p)).release());
		}
}

// the Delaunay property: no point strictly inside a triangle's circumcircle
uint circumcircleViolations(SphericalDelaunyTriangulation &triang, hcSetStorage<DelPoint> &storage)
{
	uint violations = 0;
	for (uint t = 0; t <= triang.vertices.lastOccSlot; ++t)
		if (triang.vertices.occupied[t])
			for (uint p = 0; p <= storage.lastOccSlot; ++p)
				if (storage.occupied[p] && !triang.vertices[t].hasMember(storage[p])
					&& triang.vertices[t].isPointInCircumSphere(storage[p]))
					++violations;
	return violations;
}

class SphericalTriangulation : public HeadlessGL
{
protected:
	void SetUp() override
	{
		HeadlessGL::SetUp();
		DelPoint::resetID();
		DelVert::resetID();
	}
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// building it

TEST_F(SphericalTriangulation, ANewTriangulationIsEmpty)
{
	const SphericalDelaunyTriangulation triang(100, 0);
	EXPECT_EQ(triang.classID, 0u);
	EXPECT_EQ(triang.vertices.numOccupiedSlots, 0u);
	EXPECT_EQ(triang.points.numOccupiedSlots, 0u);
	EXPECT_TRUE(triang.boundaryVertices.empty());
	EXPECT_TRUE(triang.boundaryPoints.empty());
	EXPECT_EQ(triang.numTooFlat, 0u);
}

TEST_F(SphericalTriangulation, InsertionGivesADelaunayTriangulationOfAllThePoints)
{
	hcSetStorage<DelPoint> storage(16);
	patch(storage, 6);
	SphericalDelaunyTriangulation triang(1000, 0);
	bool made = false;
	const std::string out = quietly([&] {
		made = triang.createTriangulation(storage);
		triang.findBoundaryPoints();
	});
	ASSERT_TRUE(made);
	EXPECT_NE(out.find("Triangulation created! Num triangles: 59"), std::string::npos)				<< out;
	EXPECT_EQ(triang.points.numOccupiedSlots, 36u)													<< "every point in it";
	EXPECT_EQ(triang.vertices.numOccupiedSlots, 2u * 36u - 2u - triang.numBoundaryPoints)			<< "Euler: 2n - 2 - h";
	EXPECT_EQ(triang.vertices.numOccupiedSlots, 59u);
	EXPECT_EQ(circumcircleViolations(triang, storage), 0u)											<< "Delaunay";
	for (uint t = 0; t <= triang.vertices.lastOccSlot; ++t)
		if (triang.vertices.occupied[t])
		{
			const DelVert &v = triang.vertices[t];
			EXPECT_GT(dot(v.point0->coordsCart, cross(v.point1->coordsCart, v.point2->coordsCart)), 0.0)	<< "counter-clockwise";
			for (DelVert *n : {v.vert0, v.vert1, v.vert2})
				if (n != nullptr)
				{
					EXPECT_TRUE(v.isNeighborOf(*n))													<< "linked both ways";
				}
		}
}

TEST_F(SphericalTriangulation, TriangleOnTheStereographicProjectionGivesTheSameKindOfTriangulation)
{
	// TS1: createTriangulation_proj fell off its end without its bool - the program trapped (SIGILL), the Delaunay
	// application's first frame. The stereographic projection maps circles to circles: Triangle's planar Delaunay
	// triangulation is one on the sphere.
	hcSetStorage<DelPoint> storage(16);
	patch(storage, 4);
	SphericalDelaunyTriangulation triang(1000, 0);
	bool made = false;
	const std::string out = quietly([&] {
		made = triang.createTriangulation_proj(storage);
		triang.findBoundaryPoints();
	});
	EXPECT_TRUE(made);
	EXPECT_EQ(out.find("Dump projected points"), std::string::npos)									<< "TS8: debugging only";
	EXPECT_EQ(out.find("Dumping projection"), std::string::npos);
	EXPECT_EQ(triang.points.numOccupiedSlots, 16u);
	EXPECT_EQ(triang.vertices.numOccupiedSlots, 2u * 16u - 2u - triang.numBoundaryPoints)			<< "Euler: 2n - 2 - h";
	EXPECT_EQ(circumcircleViolations(triang, storage), 0u)											<< "Delaunay on the sphere";
}

TEST_F(SphericalTriangulation, FewerThanThreePointsAreReported)
{
	hcSetStorage<DelPoint> storage(4);
	storage.appendElement(*std::make_unique<DelPoint>(Vec3D(r_sol, 1.5, 0.0)).release());
	storage.appendElement(*std::make_unique<DelPoint>(Vec3D(r_sol, 1.5, 0.1)).release());
	SphericalDelaunyTriangulation triang(100, 0);
	bool made = true;
	testing::internal::CaptureStderr();
	quietly([&] { made = triang.createTriangulation(storage); });
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_FALSE(made);
	EXPECT_NE(err.find("To few data points (2)"), std::string::npos)								<< err;
}

TEST_F(SphericalTriangulation, AnEmptySlotAmongTheFirstThreeTakesNoPointTwice)
{
	// TS14: the insertion went on from slot 3 - with slot 1 empty the seed triangle's third point is slot 3, and it was
	// inserted again: listed twice in the points, counted twice in the centre of mass
	hcSetStorage<DelPoint> storage(16);
	patch(storage, 4);
	storage.removeElement(storage[1]);
	SphericalDelaunyTriangulation triang(1000, 0);
	bool made = false;
	quietly([&] {
		made = triang.createTriangulation(storage);
		triang.findBoundaryPoints();
	});
	ASSERT_TRUE(made);
	EXPECT_EQ(triang.points.numOccupiedSlots, 15u)													<< "each point once";
	EXPECT_EQ(triang.vertices.numOccupiedSlots, 2u * 15u - 2u - triang.numBoundaryPoints)			<< "Euler: 2n - 2 - h";
	EXPECT_EQ(circumcircleViolations(triang, storage), 0u);
}

TEST_F(SphericalTriangulation, APointInsertedInsideAddsTwoTriangles)
{
	hcSetStorage<DelPoint> storage(16);
	patch(storage, 4);
	SphericalDelaunyTriangulation triang(1000, 0);
	quietly([&] { triang.createTriangulation(storage); });
	const uint before = triang.vertices.numOccupiedSlots;
	DelPoint inside(Vec3D(r_sol, 1.5, 0.01));
	bool valid = false;
	bool inserted = false;
	quietly([&] { inserted = triang.insertDataPoint(&inside, &valid); });
	EXPECT_TRUE(inserted);
	EXPECT_TRUE(valid);
	EXPECT_EQ(triang.vertices.numOccupiedSlots, before + 2)										<< "an interior point: two more";
	EXPECT_EQ(triang.points.numOccupiedSlots, 17u);
	storage.appendElement(inside);																	// for the check; given back below
	EXPECT_EQ(circumcircleViolations(triang, storage), 0u);
	storage.extractElement(inside);
}

TEST_F(SphericalTriangulation, ACavityOfMoreThanAHundredNewTrianglesIsRefusedCleanly)
{
	// TS4: insertion wrote its new triangles into 100 slots before checking the count - past them for a large cavity;
	// TS5: its deletion list leaked on that return. 120 points on a circle are all on every circumcircle: the centre's
	// cavity is the whole triangulation, 120 new triangles.
	hcSetStorage<DelPoint> storage(128);
	for (int i = 0; i < 120; ++i)
		storage.appendElement(*std::make_unique<DelPoint>(Vec3D(r_sol, PI / 2 + 0.1 * cos(2 * PI * i / 120),
																	 0.1 * sin(2 * PI * i / 120))).release());
	SphericalDelaunyTriangulation triang(1000, 0);
	quietly([&] { triang.createTriangulation(storage); });
	const uint before = triang.vertices.numOccupiedSlots;
	ASSERT_GT(before, 100u);
	DelPoint centre(Vec3D(r_sol, PI / 2, 0.0));
	bool valid = false, inserted = true;
	testing::internal::CaptureStderr();
	quietly([&] { inserted = triang.insertDataPoint(&centre, &valid); });
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_FALSE(inserted);
	EXPECT_TRUE(valid)																				<< "refused, the triangulation intact";
	EXPECT_NE(err.find("numMaxNewVerts exceeded"), std::string::npos)								<< err;
	EXPECT_EQ(triang.vertices.numOccupiedSlots, before);
}

TEST_F(SphericalTriangulation, TheInsertionsDebugLogIsClosedOnARefusal)
{
	// TS5: the debug log was left open on several returns - TS4's refusal among them; a scratch folder for "../delTriLog"
	const std::filesystem::path dir = std::filesystem::temp_directory_path() / ("DelaunayLog-" + std::to_string(getpid()));
	std::filesystem::create_directories(dir / "run");
	const std::filesystem::path keep = std::filesystem::current_path();
	const auto openFiles = [] {
		return std::distance(std::filesystem::directory_iterator("/proc/self/fd"), std::filesystem::directory_iterator{});
	};
	hcSetStorage<DelPoint> storage(128);
	for (int i = 0; i < 120; ++i)
		storage.appendElement(*std::make_unique<DelPoint>(Vec3D(r_sol, PI / 2 + 0.1 * cos(2 * PI * i / 120),
																	 0.1 * sin(2 * PI * i / 120))).release());
	SphericalDelaunyTriangulation triang(1000, 0);
	quietly([&] { triang.createTriangulation(storage); });
	DelPoint centre(Vec3D(r_sol, PI / 2, 0.0));
	bool valid = false, inserted = true;
	std::filesystem::current_path(dir / "run");
	const auto before = openFiles();
	debugTriang = true;
	testing::internal::CaptureStderr();
	quietly([&] { inserted = triang.insertDataPoint(&centre, &valid); });
	testing::internal::GetCapturedStderr();
	debugTriang = false;
	const auto after = openFiles();
	std::filesystem::current_path(keep);
	EXPECT_FALSE(inserted)																			<< "TS4's refusal";
	EXPECT_EQ(after, before)																		<< "the log closed";
	EXPECT_GT(std::filesystem::file_size(dir / "delTriLog"), 0u);
	std::filesystem::remove_all(dir);
}

TEST_F(SphericalTriangulation, WithoutItsDebugLogTheInsertionTracesToStdout)
{
	// TS15: with debugTriang set and "../delTriLog" not to be made, the trace was fprintf'd to NULL - a crash
	const std::filesystem::path dir = std::filesystem::temp_directory_path() / ("DelaunayNoLog-" + std::to_string(getpid()));
	std::filesystem::create_directories(dir / "locked" / "run");
	const std::filesystem::path keep = std::filesystem::current_path();
	hcSetStorage<DelPoint> storage(16);
	patch(storage, 4);
	SphericalDelaunyTriangulation triang(1000, 0);
	quietly([&] { triang.createTriangulation(storage); });
	DelPoint inside(Vec3D(r_sol, 1.5, 0.01));
	bool valid = false, inserted = false;
	std::filesystem::permissions(dir / "locked", std::filesystem::perms::owner_read | std::filesystem::perms::owner_exec);
	std::filesystem::current_path(dir / "locked" / "run");
	debugTriang = true;
	testing::internal::CaptureStderr();
	const std::string out = quietly([&] { inserted = triang.insertDataPoint(&inside, &valid); });
	const std::string err = testing::internal::GetCapturedStderr();
	debugTriang = false;
	std::filesystem::current_path(keep);
	std::filesystem::permissions(dir / "locked", std::filesystem::perms::owner_all);
	std::filesystem::remove_all(dir);
	EXPECT_TRUE(inserted);
	EXPECT_TRUE(valid);
	EXPECT_NE(err.find("../delTriLog cannot be written"), std::string::npos)						<< err;
	EXPECT_NE(out.find("Insert a new point to triangulation. Point ID"), std::string::npos)			<< "the log's lines on stdout";
}

TEST_F(SphericalTriangulation, ATriangulationWithoutAreaIsNotSubdivided)
{
	// TS9: the largest triangle was used before asking whether there was one - three points on one great circle make
	// a triangle of no area, and none is the largest
	hcSetStorage<DelPoint> storage(4);
	for (double phi : {0.0, 0.1, 0.2})
		storage.appendElement(*std::make_unique<DelPoint>(Vec3D(r_sol, PI / 2, phi)).release());
	SphericalDelaunyTriangulation triang(100, 0);
	quietly([&] { triang.createTriangulation(storage); });
	ASSERT_EQ(triang.vertices.numOccupiedSlots, 1u);
	testing::internal::CaptureStderr();
	quietly([&] { triang.subdivideTriangulation(storage, 1E-3f, 10); });
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find("no triangle with an area"), std::string::npos)								<< err;
	EXPECT_EQ(storage.numOccupiedSlots, 3u)															<< "nothing added";
}

TEST_F(SphericalTriangulation, SubdivisionSplitsTheLargestTriangles)
{
	// TS2: a "../delTriLog" was truncated on every subdivision, debugging or not - looked for in a scratch folder
	// TS3: the new points that could not be inserted leaked (LeakSanitizer); this runs under it now
	const std::filesystem::path dir = std::filesystem::temp_directory_path() / ("DelaunaySubdivide-" + std::to_string(getpid()));
	std::filesystem::create_directories(dir / "run");
	const std::filesystem::path keep = std::filesystem::current_path();
	std::filesystem::current_path(dir / "run");

	hcSetStorage<DelPoint> storage(16);
	patch(storage, 4);
	SphericalDelaunyTriangulation triang(1000, 0);
	std::string out = quietly([&] {
		triang.createTriangulation(storage);
		triang.subdivideTriangulation(storage, 1E-3f, 20);
	});
	std::filesystem::current_path(keep);
	EXPECT_FALSE(std::filesystem::exists(dir / "delTriLog"))										<< "no log without debugTriang";
	std::filesystem::remove_all(dir);

	EXPECT_GT(triang.vertices.numOccupiedSlots, 21u)												<< "from 16 points' 21";
	EXPECT_GT(storage.numOccupiedSlots, 16u)														<< "the inserted midpoints given to the storage";
	EXPECT_EQ(triang.points.numOccupiedSlots, storage.numOccupiedSlots);
	EXPECT_NE(out.find("Subtriangulation concluded"), std::string::npos)							<< out;
	EXPECT_EQ(circumcircleViolations(triang, storage), 0u);
}

TEST_F(SphericalTriangulation, ItsDebugDumpIsWrittenNextToTheWorkingFolderOrReported)
{
	// TS11: the two files were written without asking whether they opened - a crash where they cannot be made
	const std::filesystem::path dir = std::filesystem::temp_directory_path() / ("DelaunayDump-" + std::to_string(getpid()));
	std::filesystem::create_directories(dir / "run");
	std::filesystem::create_directories(dir / "locked" / "run");
	const std::filesystem::path keep = std::filesystem::current_path();
	hcSetStorage<DelPoint> storage(16);
	patch(storage, 3);
	SphericalDelaunyTriangulation triang(100, 0);
	quietly([&] { triang.createTriangulation(storage); });

	std::filesystem::current_path(dir / "run");
	triang.dumpVerticesAndPointsToFile();
	std::filesystem::current_path(keep);
	EXPECT_GT(std::filesystem::file_size(dir / "delTriVertices"), 0u);
	EXPECT_GT(std::filesystem::file_size(dir / "delTriPoints"), 0u);

	std::filesystem::permissions(dir / "locked", std::filesystem::perms::owner_read | std::filesystem::perms::owner_exec);
	std::filesystem::current_path(dir / "locked" / "run");
	testing::internal::CaptureStderr();
	triang.dumpVerticesAndPointsToFile();
	const std::string err = testing::internal::GetCapturedStderr();
	std::filesystem::current_path(keep);
	std::filesystem::permissions(dir / "locked", std::filesystem::perms::owner_all);
	EXPECT_NE(err.find("delTriVertices"), std::string::npos)										<< err;
	std::filesystem::remove_all(dir);
}

//------------------------------------------------------------------------------------------------------------
// what it tells

TEST_F(SphericalTriangulation, ItsAreaIsTheTrianglesAndItsLargestOneIsFound)
{
	hcSetStorage<DelPoint> storage(16);
	patch(storage, 4);
	SphericalDelaunyTriangulation triang(1000, 0);
	quietly([&] { triang.createTriangulation(storage); });
	triang.computeArea();
	double sum = 0.0, largest = 0.0;
	const DelVert *largestOne = nullptr;
	for (uint t = 0; t <= triang.vertices.lastOccSlot; ++t)
		if (triang.vertices.occupied[t])
		{
			sum += triang.vertices[t].area;
			if (triang.vertices[t].area > largest)
			{
				largest = triang.vertices[t].area;
				largestOne = &triang.vertices[t];
			}
		}
	EXPECT_NEAR(triang.area, sum, sum * 1E-5);
	EXPECT_EQ(triang.getLargestTriangle(), largestOne);
	EXPECT_FLOAT_EQ(triang.getLargestTriangleArea(), static_cast<float>(largest));
	float radius = 0.0f;
	const std::string out = quietly([&] { radius = triang.getRadiusOfSphere(); });
	EXPECT_FLOAT_EQ(radius, static_cast<float>(r_sol));
	EXPECT_EQ(out.find("radius: "), std::string::npos)												<< "TS8: it printed itself on every call";
}

TEST_F(SphericalTriangulation, TheBoundaryIsWhereNeighboursAreMissing)
{
	hcSetStorage<DelPoint> storage(16);
	patch(storage, 4);
	SphericalDelaunyTriangulation triang(1000, 0);
	quietly([&] { triang.createTriangulation(storage); });
	triang.findBoundaryPoints();
	uint open = 0;
	for (uint t = 0; t <= triang.vertices.lastOccSlot; ++t)
		if (triang.vertices.occupied[t] && triang.vertices[t].isOnBoundary())
			++open;
	EXPECT_EQ(triang.numBoundaryVertices, open);
	for (uint i = 0; i < triang.numBoundaryVertices; ++i)
		EXPECT_TRUE(triang.boundaryVertices[i]->isOnBoundary());
	EXPECT_EQ(triang.vertices.numOccupiedSlots, 2u * 16u - 2u - triang.numBoundaryPoints);
}

TEST_F(SphericalTriangulation, TheCentreOfMassIsTheMeanDirectionAtTheFirstPointsRadius)
{
	hcSetStorage<DelPoint> storage(16);
	patch(storage, 4, 2.0 * r_sol);
	SphericalDelaunyTriangulation triang(1000, 0);
	quietly([&] { triang.createTriangulation(storage); });
	Vec3D mean(0.0, 0.0, 0.0);
	for (uint p = 0; p <= storage.lastOccSlot; ++p)
		if (storage.occupied[p])
			mean = Vec3D(mean[0] + storage[p].coordsCart[0], mean[1] + storage[p].coordsCart[1], mean[2] + storage[p].coordsCart[2]);
	const Vec3D &com = triang.getCenterOfMass();
	EXPECT_EQ(&com, &triang.centerOfMass);
	EXPECT_DOUBLE_EQ(com[0], 2.0 * r_sol)															<< "TS12: it went through a float";
	const Vec3D dir(sin(com[1]) * cos(com[2]), sin(com[1]) * sin(com[2]), cos(com[1]));
	EXPECT_NEAR(dot(dir, mean) / sqrt(dot(mean, mean)), 1.0, 1E-9);
}

TEST_F(SphericalTriangulation, AnEmptyTriangulationsCentreOfMassIsZero)
{
	// TS12: with no points it divided by zero - NaN
	SphericalDelaunyTriangulation triang(100, 0);
	const Vec3D &com = triang.getCenterOfMass();
	EXPECT_EQ(com[0], 0.0);
	EXPECT_EQ(com[1], 0.0);
	EXPECT_EQ(com[2], 0.0);
}

TEST_F(SphericalTriangulation, ItsExportIsTheSurfaceTheWireAndTheVoronoiVertices)
{
	hcSetStorage<DelPoint> storage(16);
	patch(storage, 4);
	SphericalDelaunyTriangulation triang(1000, 0);
	quietly([&] { triang.createTriangulation(storage); });
	hcDObject3D surf, wire, voronoi;
	quietly([&] { triang.exportTriangulation(surf, wire, voronoi, 1.0f / r_sol); });
	const uint n = triang.vertices.numOccupiedSlots;
	ASSERT_TRUE(surf.isSlotOccupied(0));
	EXPECT_EQ(surf.elementAt(0).numVertices, 3 * n);
	EXPECT_EQ(surf.elementAt(0).numIndices, 3 * n);
	EXPECT_EQ(wire.elementAt(0).numVertices, 3 * n);
	EXPECT_EQ(wire.elementAt(0).numIndices, 6 * n)													<< "three sides, two ends each";
	EXPECT_EQ(voronoi.elementAt(0).numVertices, n)													<< "a circumcentre per triangle";
	// the first triangle's circumcentre at the sphere's radius, in drawing units
	const DelVert &first = triang.vertices[0];
	const auto &vd = voronoi.elementAt(0).vbo_frag_data[0];
	EXPECT_NEAR(vd[0], first[0], 1E-6);
	EXPECT_NEAR(vd[1], first[1], 1E-6);
	EXPECT_NEAR(vd[2], first[2], 1E-6);
}

//------------------------------------------------------------------------------------------------------------
// field lines

namespace {

// a field line of two samples, from the photosphere to the point at 2.5 r_sol: fte = (1 / 2.5)^2 (bLow / bHigh)^2
void line(Magline3D &l, double theta, double phi, double bLow, double bHigh)
{
	l.Magline::init();
	l.numSamples	= 2;
	l.posdata[0]	= Vec3D(r_sol, theta, phi);
	l.posdata[1]	= Vec3D(2.5 * r_sol, theta, phi);
	l.magdata[0]	= Vec3D(bLow, 0.0, 0.0);
	l.magdata[1]	= Vec3D(bHigh, 0.0, 0.0);
	l.valid			= true;
}

}	// namespace

TEST_F(SphericalTriangulation, AFieldLineTriangulationsCharacteristicsComeFromItsPoints)
{
	hcSetStorage<DelPoint> storage(16);
	std::vector<std::unique_ptr<Magline3D>> lines;
	srand(7);
	for (int i = 0; i < 9; ++i)
	{
		const double t = 1.4 + 0.1 * (i / 3), p = -0.1 + 0.1 * (i % 3) + 0.001 * (rand() % 10);
		auto *point = std::make_unique<DelPoint>(Vec3D(2.5 * r_sol, t, p), Vec3D(0.0, 0.0, 0.0)).release();
		lines.push_back(std::make_unique<Magline3D>());
		line(*lines.back(), t, p, 2.0 + i, 0.04);
		static_cast<DelPointPayloadMag *>(point->payload.get())->magline = lines.back().get();
		storage.appendElement(*point);
	}
	MaglineTriangulation triang(100);
	EXPECT_EQ(triang.classID, 1u);
	EXPECT_EQ(triang.flux, 0.0f);
	quietly([&] {
		triang.createTriangulation(storage);
		triang.determineCharacteristics();
	});
	ASSERT_GT(triang.vertices.numOccupiedSlots, 0u);
	const auto &first = *static_cast<DelPointPayloadMag *>(storage[0].payload.get());
	EXPECT_NEAR(first.fte, 1.0 / 6.25 * (2.0 / 0.04) * (2.0 / 0.04), 1E-2)							<< "the points' characteristics";
	EXPECT_EQ(triang.flux, 0.0f)																	<< "no triangle marked part of a tube";
	EXPECT_DOUBLE_EQ(triang.centerOfMass[0], 2.5 * r_sol)											<< "TS12: it went through a float";
}

TEST_F(SphericalTriangulation, AFieldLineExportGivesEachVertexItsPointsValueOnTheScale)
{
	// TS6: the second and third vertices' texture coordinate was set on the first - the first ended with the third's,
	// the other two kept none. TS13: the scale was value / (max - min) - beyond 1, and the red channel, value * 255,
	// overflowed its unsigned char (UBSan); it is (value - min) / (max - min)
	hcSetStorage<DelPoint> storage(16);
	std::vector<std::unique_ptr<Magline3D>> lines;
	srand(7);
	for (int i = 0; i < 9; ++i)
	{
		const double t = 1.4 + 0.1 * (i / 3), p = -0.1 + 0.1 * (i % 3) + 0.001 * (rand() % 10);
		auto *point = std::make_unique<DelPoint>(Vec3D(2.5 * r_sol, t, p), Vec3D(0.0, 0.0, 0.0)).release();
		lines.push_back(std::make_unique<Magline3D>());
		line(*lines.back(), t, p, 2.0 + i, 0.04);
		static_cast<DelPointPayloadMag *>(point->payload.get())->magline = lines.back().get();
		storage.appendElement(*point);
	}
	MaglineTriangulation triang(100);
	hcDObject3D surf, wire, voronoi;
	quietly([&] {
		triang.createTriangulation(storage);
		triang.determineCharacteristics();
		triang.exportTriangulation(surf, wire, voronoi, 1.0f / r_sol, TEX_FTE);
	});
	float lo = 1E36f, hi = -1E36f;
	for (uint p = 0; p <= storage.lastOccSlot; ++p)
		if (storage.occupied[p])
		{
			const float fte = static_cast<DelPointPayloadMag *>(storage[p].payload.get())->fte;
			lo = std::min(lo, fte);
			hi = std::max(hi, fte);
		}
	const auto &frag = surf.elementAt(0);
	uint t = 0;
	for (uint i = 0; i <= triang.vertices.lastOccSlot; ++i)
		if (triang.vertices.occupied[i])
		{
			const DelVert &v = triang.vertices[i];
			const DelPoint *corners[3] = {v.point0, v.point1, v.point2};
			for (uint c = 0; c < 3; ++c)
			{
				const float value = (static_cast<DelPointPayloadMag *>(corners[c]->payload.get())->fte - lo) / (hi - lo);
				EXPECT_NEAR(frag.vbo_frag_data[3 * t + c][3], value, 1E-5)							<< "triangle " << t << " corner " << c;
				EXPECT_GE(frag.vbo_frag_data[3 * t + c][3], 0.0f);
				EXPECT_LE(frag.vbo_frag_data[3 * t + c][3], 1.0f);
			}
			++t;
		}
}

// TS10: the copies were the compiler's - the malloc'd boundary arrays shared, freed twice. Nothing copies one.
static_assert(!std::is_copy_constructible_v<SphericalDelaunyTriangulation>
			  && !std::is_copy_assignable_v<SphericalDelaunyTriangulation>, "a triangulation is not copied");
static_assert(!std::is_copy_constructible_v<MaglineTriangulation> && !std::is_copy_assignable_v<MaglineTriangulation>);

//------------------------------------------------------------------------------------------------------------
// the contract

static_assert(!std::is_move_constructible_v<SphericalDelaunyTriangulation>
			  && !std::is_move_assignable_v<SphericalDelaunyTriangulation>, "nor moved: its Triangle wrapper is neither (WT4)");
static_assert(std::has_virtual_destructor_v<SphericalDelaunyTriangulation>, "a field-line one is deleted through the base");
static_assert(!std::is_convertible_v<uint, MaglineTriangulation>, "explicit: a count is no triangulation");

TEST_F(SphericalTriangulation, ATriangulationBuiltAgainStartsAfresh)
{
	// under LeakSanitizer: the second build frees the first one's triangles
	hcSetStorage<DelPoint> storage(16);
	patch(storage, 4);
	SphericalDelaunyTriangulation triang(1000, 0);
	quietly([&] {
		triang.createTriangulation(storage);
		triang.createTriangulation_proj(storage);
		triang.findBoundaryPoints();
	});
	EXPECT_EQ(triang.points.numOccupiedSlots, 16u);
	EXPECT_EQ(triang.vertices.numOccupiedSlots, 2u * 16u - 2u - triang.numBoundaryPoints);
	quietly([&] {
		triang.createTriangulation(storage);
		triang.findBoundaryPoints();
	});
	EXPECT_EQ(triang.points.numOccupiedSlots, 16u);
	EXPECT_EQ(triang.vertices.numOccupiedSlots, 2u * 16u - 2u - triang.numBoundaryPoints);
}

TEST_F(SphericalTriangulation, AFieldLineTriangulationIsFreedThroughTheBase)
{
	// under ASan and LeakSanitizer: its triangles and their field-line payloads, through the virtual destructor
	hcSetStorage<DelPoint> storage(16);
	for (int i = 0; i < 4; ++i)
		storage.appendElement(*std::make_unique<DelPoint>(Vec3D(r_sol, 1.4 + 0.1 * (i % 2), 0.1 * (i / 2)), 1u).release());
	std::unique_ptr<SphericalDelaunyTriangulation> triang = std::make_unique<MaglineTriangulation>(100);
	quietly([&] { triang->createTriangulation(storage); });
	ASSERT_EQ(triang->vertices.numOccupiedSlots, 2u);
	EXPECT_NE(triang->vertices[0].payload, nullptr)												<< "a field-line one's";
	triang.reset();
}
