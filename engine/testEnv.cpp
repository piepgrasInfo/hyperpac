#include "engine/testEnv.h"
#include "engine/hcNode.h"
#include "engine/hcCSP.h"
#include "engine/hcTime.h"
#include "engine/hcProjection.h"
#include "engine/math/hcLine.h"
#include "engine/math/hcSphere.h"
#include "src/carRotInfo.h"
#include "engine/hcConstants.h"
#include "engine/hcOrbit.h"
#include "engine/math/hcGraph.h"
#include "engine/math/hcPlane.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <utility>

using namespace std;


ComplexCudaClass::ComplexCudaClass(const ComplexCudaClass &other) :
	array(other.array),
	fArray(other.fArray)
{}

ComplexCudaClass::ComplexCudaClass(ComplexCudaClass &&other) noexcept :
	array(std::move(other.array)),
	fArray(std::move(other.fArray))
{
#ifdef CUDA
	d_memStruct			= std::exchange(other.d_memStruct, nullptr);
	onDevice			= std::exchange(other.onDevice, false);
#endif
}

ComplexCudaClass::~ComplexCudaClass(){

#ifdef CUDA
	clear_GPU();
#endif
}

ComplexCudaClass &ComplexCudaClass::operator=(const ComplexCudaClass &other){

	ComplexCudaClass copy(other);
	return *this = std::move(copy);
}

ComplexCudaClass &ComplexCudaClass::operator=(ComplexCudaClass &&other) noexcept{

	if(this == &other)
		return *this;

	clear();
	array				= std::move(other.array);
	fArray				= std::move(other.fArray);
#ifdef CUDA
	d_memStruct			= std::exchange(other.d_memStruct, nullptr);
	onDevice			= std::exchange(other.onDevice, false);
#endif
	return *this;
}

uint ComplexCudaClass::numElements() const{

	return static_cast<uint>(array.size());
}

void ComplexCudaClass::clear(){

	array.clear();
	fArray.clear();
#ifdef CUDA
	clear_GPU();
#endif
}

bool ComplexCudaClass::fillArray_CPU(uint count){

	clear();
	for(uint i=0; i<count; ++i)
	{
		array.emplace_back(static_cast<double>(i), 0.0, 0.0);
		fArray.push_back(static_cast<float>(i * 1.1));
	}

	return true;
}

void ComplexCudaClass::dump(bool withContent) const{

	printf("CudaAllocator::dump:-----------------------------------------------------------------------\n");
	printf("Address in memory (this):\t%p\n", static_cast<const void *>(this));
	printf("numElements:\t%u\n", numElements());
	printf("array:\t\t%p\n", static_cast<const void *>(array.data()));
	printf("fArray:\t\t%p\n", static_cast<const void *>(fArray.data()));
#ifdef CUDA
	printf("d_memStruct:\t%p\n", static_cast<const void *>(d_memStruct));
#endif
	if(withContent)
	{
		printf("Dumping array:\n");
		for(uint i=0; i<numElements(); ++i)
			printf("i = %u - array[i]:\t%E, fArray[i]:\t%E\n", i, array[i][0], static_cast<double>(fArray[i]));
	}

	fflush(stdout);
}

void testCudaAlloc(){

	ComplexCudaClass cAlloc;

	cAlloc.fillArray_CPU(10);
#ifdef CUDA
	if(cAlloc.fillArray_GPU(10))
		printf("Allocator filled by GPU\n");
	else
		printf("Allocator not filled by GPU: the host's elements stay\n");
#endif
	cAlloc.dump(true);
}



void solarSystemStuff(){

    // This here computes phi0 of the sun
    if(crInfoList::numCRinList == 0 && !crInfoList::initStaticMembers())  // the program loads it at start
    {
        printf("solarSystemStuff: the list of Carrington rotations cannot be read\n");
        return;
    }
    const hcDate j2000(2000, 0, 0, 12, 0, 0);
    hcDate carStart;
    carStart    = crInfoList::getStartDate(1957);
    const auto dt       = static_cast<double>((j2000 - carStart) / hcDate::facSec);  // s
    const double dPhi   = dt * (2 * PI / (27.2753 * 86400));
    hcOrbit earthOrbit(    1.00000261 * AU,  0.01671123, -0.00001531 * deg2rad, 100.46457166    * deg2rad, 102.93768193 * deg2rad, 0,
                           0.00000562 * AU, -0.00004392, -0.01294668 * deg2rad, 35999.37244981  * deg2rad, 0.32327364   * deg2rad, 0, 0);

    const Vec3D earthPos  = earthOrbit.evaluateAt(j2000);
    const double phi_e    = atan2(earthPos[1], earthPos[0]);
    double phi0_sun = phi_e + dPhi;
    while(phi0_sun >= 2 * PI)
        phi0_sun -= 2 * PI;
    while(phi0_sun < 0)
        phi0_sun += 2 * PI;

    printf("earthPos:\n");
    earthPos.dump();
    printf("Phi_e: %E\n", phi_e);
    printf("carStart:\n");
    carStart.dump();
    printf("dt: %.0f, dPhi: %E\n", dt, dPhi);
    printf("phi0_sun: %E\n", phi0_sun);
}

void testAstar(){

    hcGraph_YdirYweight graph(1);                   // owns the nodes: they are made for it
    hcGraphNode_YdirYweight &nodeStart  = *new hcGraphNode_YdirYweight(1);
    hcGraphNode_YdirYweight &nodeA      = *new hcGraphNode_YdirYweight(1);
    hcGraphNode_YdirYweight &nodeB      = *new hcGraphNode_YdirYweight(1);
    hcGraphNode_YdirYweight &nodeC      = *new hcGraphNode_YdirYweight(1);
    hcGraphNode_YdirYweight &nodeGoal   = *new hcGraphNode_YdirYweight(1);

    nodeStart.forwardCost = 2.0;
    nodeStart.setName("startNode");
    nodeA.forwardCost = 2.0;
    nodeA.setName("nodeA");
    nodeB.forwardCost = 1.0;
    nodeB.setName("nodeB");
    nodeC.forwardCost = 1.0;
    nodeC.setName("nodeC");
    nodeGoal.forwardCost = 0.0;
    nodeGoal.setName("nodeGoal");

    nodeStart.setNeighbor(&nodeA, 1.0, 1);
    nodeStart.setNeighbor(&nodeB, 1.0, 1);
    nodeA.setNeighbor(&nodeC, 1.0, 1);
    nodeB.setNeighbor(&nodeC, 2.0, 1);
    nodeC.setNeighbor(&nodeGoal, 3, 1);

    graph.appendElement(nodeStart);
    graph.appendElement(nodeA);
    graph.appendElement(nodeB);
    graph.appendElement(nodeC);
    graph.appendElement(nodeGoal);

    const hcAstarNode_dirGraph rootNode(nullptr, &nodeStart, 0);
    hcAstarSearch treeSearch(rootNode);
    treeSearch.treeSearch();
    treeSearch.clearUpSolution();
    printf("---------------- Tree search:\n");
    treeSearch.dump();
    treeSearch.graphSearch();
    treeSearch.clearUpSolution();
    printf("---------------- Graph search:\n");
    treeSearch.dump();
}

void testCSP(){

    const std::array<uint, 2> all_01 = {0, 1};
    const std::array<uint, 2> all_10 = {1, 0};
    const std::array<uint, 2> all_02 = {0, 2};
    const std::array<uint, 2> all_20 = {2, 0};
    const std::array<uint, 2> all_12 = {1, 2};
    const std::array<uint, 2> all_21 = {2, 1};

    // the relations share the combinations and do not own them: they outlive the problem, declared before it
    hcCSP_allowedCombination combination_01(all_01);
    hcCSP_allowedCombination combination_10(all_10);
    hcCSP_allowedCombination combination_02(all_02);
    hcCSP_allowedCombination combination_20(all_20);
    hcCSP_allowedCombination combination_12(all_12);
    hcCSP_allowedCombination combination_21(all_21);

    auto *cn_WA_NT = new hcCSP_constraintNode(2);
    cn_WA_NT->relation.appendElement(combination_01);
    cn_WA_NT->relation.appendElement(combination_10);
    cn_WA_NT->relation.appendElement(combination_02);
    cn_WA_NT->relation.appendElement(combination_20);
    cn_WA_NT->relation.appendElement(combination_12);
    cn_WA_NT->relation.appendElement(combination_21);

    auto *cn_WA_SA  = new hcCSP_constraintNode(*cn_WA_NT);
    auto *cn_NT_SA  = new hcCSP_constraintNode(*cn_WA_NT);
    auto *cn_NT_Q   = new hcCSP_constraintNode(*cn_WA_NT);
    auto *cn_SA_Q   = new hcCSP_constraintNode(*cn_WA_NT);
    auto *cn_SA_NSW = new hcCSP_constraintNode(*cn_WA_NT);
    auto *cn_SA_V   = new hcCSP_constraintNode(*cn_WA_NT);
    auto *cn_Q_NSW  = new hcCSP_constraintNode(*cn_WA_NT);
    auto *cn_V_NSW  = new hcCSP_constraintNode(*cn_WA_NT);

    auto *WA = new hcCSP_variableNode(3);
    auto *NT = new hcCSP_variableNode(3);
    auto *SA = new hcCSP_variableNode(3);
    auto *Q = new hcCSP_variableNode(3);
    auto *NSW = new hcCSP_variableNode(3);
    auto *V = new hcCSP_variableNode(3);
    auto *T = new hcCSP_variableNode(3);

    WA->setName("WA");
    NT->setName("NT");
    SA->setName("SA");
    Q->setName("Q");
    NSW->setName("NSW");
    V->setName("V");
    T->setName("T");

    cn_WA_NT->setName("WA <-> NT");
    cn_WA_NT->setNeighbor(*WA);
    cn_WA_NT->setNeighbor(*NT);
    cn_WA_NT->initialize();

    cn_WA_SA->setName("WA <-> SA");
    cn_WA_SA->setNeighbor(*WA);
    cn_WA_SA->setNeighbor(*SA);
    cn_WA_SA->initialize();

    cn_NT_SA->setName("NT <-> SA");
    cn_NT_SA->setNeighbor(*NT);
    cn_NT_SA->setNeighbor(*SA);
    cn_NT_SA->initialize();

    cn_NT_Q->setName("NT <-> Q");
    cn_NT_Q->setNeighbor(*NT);
    cn_NT_Q->setNeighbor(*Q);
    cn_NT_Q->initialize();

    cn_SA_Q->setName("SA <-> Q");
    cn_SA_Q->setNeighbor(*SA);
    cn_SA_Q->setNeighbor(*Q);
    cn_SA_Q->initialize();

    cn_SA_NSW->setName("SA <-> NSW");
    cn_SA_NSW->setNeighbor(*SA);
    cn_SA_NSW->setNeighbor(*NSW);
    cn_SA_NSW->initialize();

    cn_SA_V->setName("SA <-> V");
    cn_SA_V->setNeighbor(*SA);
    cn_SA_V->setNeighbor(*V);
    cn_SA_V->initialize();

    cn_Q_NSW->setName("Q <-> NSW");
    cn_Q_NSW->setNeighbor(*NSW);
    cn_Q_NSW->setNeighbor(*Q);
    cn_Q_NSW->initialize();

    cn_V_NSW->setName("V <-> NSW");
    cn_V_NSW->setNeighbor(*V);
    cn_V_NSW->setNeighbor(*NSW);
    cn_V_NSW->initialize();

    hcCSP_graph problem;
    problem.appendConstraint(*cn_WA_NT);
    problem.appendConstraint(*cn_WA_SA);
    problem.appendConstraint(*cn_NT_SA);
    problem.appendConstraint(*cn_NT_Q);
    problem.appendConstraint(*cn_SA_Q);
    problem.appendConstraint(*cn_SA_NSW);
    problem.appendConstraint(*cn_SA_V);
    problem.appendConstraint(*cn_Q_NSW);
    problem.appendConstraint(*cn_V_NSW);

    problem.appendVariable(*WA);
    problem.appendVariable(*SA);
    problem.appendVariable(*NSW);
    problem.appendVariable(*NT);
    problem.appendVariable(*Q);
    problem.appendVariable(*V);
    problem.appendVariable(*T);

    printf("-------------------------------------------------------------------------\n");
    printf("-------------------------------------------------------------------------\n");
    printf("-------------------------------------------------------------------------\n");
    printf("-------------------------------------------------------------------------\n");
    printf("-------------------------------------------------------------------------\n");
    printf("-------------------------------------------------------------------------\n");
    printf("-------------------------------------------------------------------------\n");


    problem.solve();
    if(problem.solution != nullptr)
        problem.solution->dump();

}

void testStereoProj(){

    const Vec3D pos 			= Vec3D(1.0, 0.0, 0.0);
    Vec3D tangentPoint	= Vec3D(0.0, 0.0, -1.0);
    tangentPoint = tangentPoint.convCoordCart2Spher();
    printf("Converted pso:\n");
    tangentPoint.dump();

    Vec2D tangent;
    tangent(0) = tangentPoint[1];
    tangent(1) = tangentPoint[2];

    Vec3D sphereCenter;
    sphereCenter.zero();

    const hcProjectionStereo stereoProj(tangent, sphereCenter, 1.0);

    Vec2D res;

    stereoProj.project(pos, res);

    res.dump();

}

void testTime(){

    hcDate date;

    // ---------------------------------------------------------------------------------------------------------------
    // all leap seconds
    // ---------------------------------------------------------------------------------------------------------------
    printf("****************************************************************************************\n");
    date.set(1972, 5, 29, 23, 59, 59, HC_UTC);
    date.dump();

    date.set(1972, 5, 29, 23, 59, 60, HC_UTC);
    date.dump();

    printf("****************************************************************************************\n");

    date.set(1972, 11, 30, 23, 59, 59, HC_UTC);
    date.dump();

    date.set(1972, 11, 30, 23, 59, 60, HC_UTC);
    date.dump();

    printf("****************************************************************************************\n");

    date.set(1973, 11, 30, 23, 59, 59, HC_UTC);
    date.dump();

    date.set(1973, 11, 30, 23, 59, 60, HC_UTC);
    date.dump();

    printf("****************************************************************************************\n");

    date.set(1974, 11, 30, 23, 59, 59, HC_UTC);
    date.dump();

    date.set(1974, 11, 30, 23, 59, 60, HC_UTC);
    date.dump();

    printf("****************************************************************************************\n");

    date.set(1975, 11, 30, 23, 59, 59, HC_UTC);
    date.dump();

    date.set(1975, 11, 30, 23, 59, 60, HC_UTC);
    date.dump();

    printf("****************************************************************************************\n");

    date.set(1976, 11, 30, 23, 59, 59, HC_UTC);
    date.dump();

    date.set(1976, 11, 30, 23, 59, 60, HC_UTC);
    date.dump();

    printf("****************************************************************************************\n");

    date.set(1977, 11, 30, 23, 59, 59, HC_UTC);
    date.dump();

    date.set(1977, 11, 30, 23, 59, 60, HC_UTC);
    date.dump();

    printf("****************************************************************************************\n");

    date.set(1978, 11, 30, 23, 59, 59, HC_UTC);
    date.dump();

    date.set(1978, 11, 30, 23, 59, 60, HC_UTC);
    date.dump();

    printf("****************************************************************************************\n");

	date.set(1979, 11, 30, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1979, 11, 30, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1981, 5, 29, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1981, 5, 29, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1982, 5, 29, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1982, 5, 29, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1983, 5, 29, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1983, 5, 29, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1985, 5, 29, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1985, 5, 29, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1987, 11, 30, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1987, 11, 30, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1989, 11, 30, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1989, 11, 30, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1990, 11, 30, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1990, 11, 30, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1992, 5, 29, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1992, 5, 29, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1993, 5, 29, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1993, 5, 29, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1994, 5, 29, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1994, 5, 29, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1995, 11, 30, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1995, 11, 30, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1997, 5, 29, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1997, 5, 29, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(1998, 11, 30, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1998, 11, 30, 23, 59, 60, HC_UTC);
	date.dump();

    printf("****************************************************************************************\n");

    date.set(2005, 11, 30, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(2005, 11, 30, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(2008, 11, 30, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(2008, 11, 30, 23, 59, 60, HC_UTC);
	date.dump();

	printf("****************************************************************************************\n");

	date.set(2012, 5, 29, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(2012, 5, 29, 23, 59, 60, HC_UTC);
	date.dump();

	// ---------------------------------------------------------------------------------------------------------------
	// all leap seconds
	// ---------------------------------------------------------------------------------------------------------------

	date.dump();
	date.convert2(HC_TAI);
	date.dump();
	date.convert2(HC_TT);
	date.dump();
	date.convert2(HC_UTC);
	date.dump();

	const hcDate date2 = date + 1 * hcDate::facSec;
	date.dump();
	date2.dump();
	printf("date2-date1: %lli\n", static_cast<long long>(date2 - date));
	printf("date1-date2: %lli\n", static_cast<long long>(date - date2));
	const hcDate date3 = date2 - 10 * hcDate::facSec;
	date3.dump();

	date.set(1970, 0, 0, 0, 0, 0, HC_UTC);
	date.dump();
	auto utime = static_cast<long>(date.getUnixTime());
	printf("UnixTime: %li\n", utime);

	date.setFromTT(0);
	date.dump();
	utime = static_cast<long>(date.getUnixTime());
	printf("UnixTime: %li\n", utime);

	date.set(2014, 4, 1, 11, 16, 38, HC_UTC);
	date.dump();
	utime = static_cast<long>(date.getUnixTime());
	printf("UnixTime: %li\n", utime);

	date.set(1998, 11, 30, 23, 59, 59, HC_UTC);
	date.dump();

	date.set(1998, 11, 30, 23, 59, 60, HC_UTC);
	date.setSubSecond(250, 0, 0);
	date.dump();

	date.set(1999, 0, 0, 0, 0, 0, HC_UTC);
	date.dump();

	date.set(2014, 4, 1, 11, 16, 38, HC_UTC);
	date.dump();
	date.setFromUnix(915148800000000000);
	date.dump();

	date.setFromSystemTime();
	date.dump();
}


void testSphereIntersection(){

    Vec3D spPos;
    spPos(0) = 1.0;
    spPos(1) = 0.0;
    spPos(2) = 0.0;

    Vec3D pos0;
    pos0(0) = -1.0;
    pos0(1) = 1.000001;
    pos0(2) = 0.0;

    Vec3D pos1;
    pos1(0) = 1.0;
    pos1(1) = 1.000001;
    pos1(2) = 0.0;

    const hcLine3D line(pos0, pos1);

    Vec3D res0, res1;

    const hcSphere<3> sphere(spPos, 1.0);

    line.getIntersectionsWithSphere(sphere, res0, res1);

    res0.dump();
    res1.dump();
}

void testSSObjects(){

	hcOrbit earthOrbit( 1.00000261 * AU,  0.01671123, -0.00001531 * deg2rad, 100.46457166 * deg2rad, 102.93768193 * deg2rad, 0,
						0.00000562 * AU, -0.00004392, -0.01294668 * deg2rad, 35999.37244981 * deg2rad, 0.32327364 * deg2rad, 0, 0);
	earthOrbit.dump();

	printf("\n");
	hcDate date;
	date.set(2000, 0, 0, 12, 0, 0);
	date.dump();
	earthOrbit.evaluateAt(date.absoluteTime);
	printf("\n");
	date = date + 365.25 * 86400 * hcDate::facSec;
	date.dump();
	earthOrbit.evaluateAt(date.absoluteTime);
	printf("\n");
}


void testPlanes(){

	const hcPlane3D plane0;
	plane0.dump();
}

void testCurvature(){

	constexpr uint numPoints = 100;
	std::array<Vec2D, numPoints> points{};

	for(uint i=0; i<numPoints; ++i)
	{
		const double ang	= PI/(2.0*(numPoints-1))*i;
		points[i] = Vec2D(sin(ang), cos(ang));
	}

	std::array<Vec2D, numPoints> vel{};
	std::array<Vec2D, numPoints> acc{};

	for(uint i=0; i<numPoints-1; ++i)
	{
		const Vec2D diff = points[i+1]-points[i];
		vel[i] = diff;
		vel[i] /= diff.length();
	}

	const Vec2D diff = points[numPoints-1] - points[numPoints-2];
	vel[numPoints-1] = diff;
	vel[numPoints-1] /= diff.length();

	for(uint i=0; i<numPoints-1; ++i)
	{
		const Vec2D diff_p = points[i+1]-points[i];
		const Vec2D diff_v = vel[i+1]-vel[i];

		acc[i] = diff_v;
		acc[i] /= diff_p.length();
	}

	const Vec2D diff_p = points[numPoints-1]-points[numPoints-2];
	const Vec2D diff_v = vel[numPoints-1] - vel[numPoints-2];
	acc[numPoints-1] = diff_v;
	acc[numPoints-1] /= diff_p.length();

	for(uint i=0; i<numPoints;++i)
	{
		printf("i: %u\np:\n", i);
		points[i].dump();
		printf("v:\n");
		vel[i].dump();
		printf("length: %E\n", vel[i].length());
		printf("a:\n");
		acc[i].dump();
	}
}
