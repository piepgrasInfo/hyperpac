#-----------------------------------------------------------------------------
# HyperpaC
#-----------------------------------------------------------------------------
MAKEFILE      	= Makefile
# CUDA=1 builds the GPU solvers too (nvcc), CUDA=0 only the CPU's. Not given, it follows whether nvcc is there.
ifndef CUDA
CUDA			:= $(shell command -v nvcc >/dev/null 2>&1 && echo 1 || echo 0)
endif
TARGET        	= hyperpac				# name of the binary
# the version, MAJOR.MINOR.PATCH as in hcCore; a release is tagged vMAJOR.MINOR.PATCH
VERSION_MAJOR	= 0
VERSION_MINOR	= 8
VERSION_PATCH	= 1
VERSION			:= $(VERSION_MAJOR).$(VERSION_MINOR).$(VERSION_PATCH)

####### Compiler, tools and options
DEFINES       	=  -D_DEBUG
DEFINES			+=-DPFSS_VER_MAJ=${VERSION_MAJOR}
DEFINES			+=-DPFSS_VER_MIN=${VERSION_MINOR}
DEFINES			+=-DVERSION_MAJOR=${VERSION_MAJOR}
DEFINES			+=-DVERSION_MINOR=${VERSION_MINOR}
DEFINES			+=-DVERSION_PATCH=${VERSION_PATCH}
DEFINES			+=-DHYPERPAC_VERSION=\"$(VERSION)\"
DEFINES			+= -DhcFloat=double		# floating point precision to be used
DEFINES			+= -DGUI				# GUI available?
DEFINES			+= -DVERBOSITY_LEVEL=2	# set verbosity level for debug output
DEFINES			+= -DNUMTHREADS=12		
#DEFINES		+= -DTODO				# shows hints where improvements are due
#DEFINES			+= -DPRESENTATION		# better visibility for presentation
DEFINES			+= -DRSCALE				# scales radial coordinates by a factor of r_sol for numeric stability
DEFINES			+= -DREMOVEMONOPOLE		# removes artificial magnetic monopole from magnetograms
#DEFINES			+= -DSPHERICUNITVEC		# use spherical unit vectors instead of general curvilinear (non-unit) vectors
DEFINES			+= -DANSI_DECLARATORS	# to use modern function definitions in package triangle

CXX           	= g++
CXXFLAGS      	= -pipe -g -std=c++23 -fPIE -O0 $(DEFINES) -Wall -Wextra -Wpedantic #-fsanitize=address
INCPATH       	= -I. 
INCPATH         += -I/usr/include/bullet
INCPATH         += -I/usr/include/freetype2 -I/usr/include/freetype2/freetype 
INCPATH         += -I./extern/hcCore							# hcCore, a git subtree: "engine/hcTools.h" resolves there
INCPATH         += -I./extern/cspice/include							# CSPICE as tools/fetch_external.sh unpacks it

LINK          	= g++
LFLAGS        	= -O0	
LIBS			+= -L/usr/lib64/ -L/usr/local/lib/ 
LIBS			+= -L./extern
LIBS			+= -lGLU -lglfw -lX11 -lXxf86vm -lXrandr -lXi -lXinerama -lXcursor -lGLEW -lGL -ldl# GUI stuff
LIBS 			+= -lassimp												# 3D model import library
LIBS			+= -lBulletDynamics -lBulletCollision -lLinearMath 		# Physics libraries
LIBS			+= -lpthread											# Multiprocessing library
LIBS			+= -lfreetype 											# Font library
LIBS			+= -lcfitsio 											# FITS library
LIBS			+= -lgsl -lgslcblas										# Gnu Science Library
LIBS			+= -lfftw3												# Fast Fourier Transform library 
LIBS			+= -lfreeimage											# Image processing library
LIBS			+= -l:cspice.a -lm										# NAIF spice library
DEL_FILE      	= rm -f

ifeq ($(CUDA), 1)
	DEFINES		+= -DCUDA
	CUDAPATH	= /opt/cuda
	#CUDAARCH	=-arch=sm_50
	#ifeq ($(CUDAARCH), -arch=sm_35)
	#DEFINES		+= -DCUDACC=35
	#else ifeq ($(CUDAARCH), -arch=sm_30)
	#DEFINES		+= -DCUDACC=30
	#else ifeq ($(CUDAARCH), -arch=sm_21)
	#DEFINES		+= -DCUDACC=21
	#else ifeq ($(CUDAARCH), -arch=sm_20)
	#DEFINES		+= -DCUDACC=20
	#endif
	NVCC		= nvcc
	LIBS        += -L$(CUDAPATH)/lib64/
	LIBS		+= -lcuda -lcudart
	INCPATH		+= -I$(CUDAPATH)/include
	NVCCFLAGS	= -g -G -O0 --ptxas-options=-v --maxrregcount=32 --machine 64 -x cu -rdc=true -Xcompiler -fPIC $(CUDAARCH) $(DEFINES)
endif

#######################################################################
# Header dependencies  --  GENERATED, do not edit by hand.
#
# H_<header> = the header itself + everything it pulls in.  Rules below
# list only what their source includes *directly*; make expands the rest.
# Regenerate after changing any #include:  python3 tools/genmakedeps.py
#######################################################################

H_hcHostDevice              = ./engine/hcHostDevice.h
H_hcVec                     = ./engine/math/hcVec.h $(H_hcHostDevice)
H_hcMatrix                  = ./engine/math/hcMatrix.h $(H_hcHostDevice) $(H_hcVec)
H_hcSink                    = ./extern/hcCore/engine/hcSink.h
H_hcTools                   = ./extern/hcCore/engine/hcTools.h $(H_hcSink)
H_hcSet                     = ./extern/hcCore/engine/hcSet.h $(H_hcTools)
H_hcImage                   = ./engine/hcImage.h $(H_hcTools) $(H_hcVec)
H_textureContainer          = ./engine/textureContainer.h $(H_hcSet) $(H_hcImage) $(H_hcTools)
H_hcDrawOptions             = ./engine/hcDrawOptions.h
H_glDebug                   = ./engine/glDebug.h
H_hcVecVertexData           = ./engine/hcVecVertexData.h $(H_hcVec)
H_hcDFragmentND             = ./engine/hcDFragmentND.h $(H_hcMatrix) $(H_hcDrawOptions) $(H_glDebug) \
		$(H_hcVecVertexData) $(H_hcTools)
H_hcDObjectND               = ./engine/hcDObjectND.h $(H_textureContainer) $(H_hcMatrix) $(H_hcSet) \
		$(H_hcDFragmentND) $(H_hcDrawOptions) $(H_hcVecVertexData) $(H_hcVec) $(H_hcTools)
H_hcRectangle               = ./engine/math/hcRectangle.h
H_hcPlane                   = ./engine/math/hcPlane.h $(H_hcVec)
H_hcLine                    = ./engine/math/hcLine.h $(H_hcHostDevice) $(H_hcVec) $(H_hcMatrix) \
		$(H_hcPlane)
H_hcCircle                  = ./engine/math/hcCircle.h $(H_hcHostDevice) $(H_hcVec) $(H_hcLine)
H_hcHline                   = ./engine/math/hcHline.h $(H_hcCircle) $(H_hcVec)
H_hcDFragment2D             = ./engine/hcDFragment2D.h $(H_hcRectangle) $(H_hcHline) \
		$(H_hcDFragmentND) $(H_hcVecVertexData) $(H_hcCircle) $(H_hcLine) $(H_hcVec)
H_hcDObject2D               = ./engine/hcDObject2D.h $(H_hcDObjectND) $(H_hcDFragment2D) \
		$(H_hcMatrix)
H_hcVecConstants            = ./engine/math/hcVecConstants.h $(H_hcVec)
H_hcProjection              = ./engine/hcProjection.h $(H_hcMatrix) $(H_hcVec)
H_hcConstants               = ./extern/hcCore/engine/hcConstants.h
H_hcCamera                  = ./engine/hcCamera.h $(H_hcMatrix) $(H_hcVec) $(H_hcVecConstants) \
		$(H_hcProjection) $(H_hcConstants)
H_hcLightSource             = ./engine/hcLightSource.h $(H_hcVec) $(H_hcCamera)
H_hcSceneND                 = ./engine/hcSceneND.h $(H_hcDObjectND) $(H_hcMatrix) $(H_hcLightSource) \
		$(H_hcSet) $(H_hcTools)
H_hcScene2D                 = ./engine/hcScene2D.h $(H_hcDObject2D) $(H_hcSceneND) $(H_hcMatrix) \
		$(H_hcVec)
H_physicsWrapper            = ./engine/physicsWrapper.h $(H_hcMatrix)
H_hcNode                    = ./engine/hcNode.h $(H_hcSet)
H_hcQuaternion              = ./engine/hcQuaternion.h $(H_hcHostDevice) $(H_hcVec)
H_skeleton                  = ./engine/skeleton.h $(H_hcNode) $(H_hcQuaternion) $(H_hcSet) \
		$(H_hcMatrix) $(H_hcVec)
H_hcDFragment4D             = ./engine/hcDFragment4D.h $(H_hcDFragmentND) $(H_hcMatrix)
H_hcCylinder                = ./engine/math/hcCylinder.h
H_hcSphere                  = ./engine/math/hcSphere.h $(H_hcHostDevice) $(H_hcCircle) $(H_hcVec)
H_hcDFragment3D             = ./engine/hcDFragment3D.h $(H_hcDFragmentND) $(H_hcDFragment4D) \
		$(H_hcTools) $(H_hcCylinder) $(H_hcPlane) $(H_hcSphere) $(H_hcCamera) $(H_hcVecVertexData) \
		$(H_hcLine) $(H_hcVec) $(H_hcVecConstants) $(H_hcConstants)
H_hcDObject3D               = ./engine/hcDObject3D.h $(H_physicsWrapper) $(H_skeleton) \
		$(H_hcDObjectND) $(H_hcDFragment3D) $(H_hcSet) $(H_hcMatrix)
H_hcScene3D                 = ./engine/hcScene3D.h $(H_hcSceneND) $(H_hcDObject3D) \
		$(H_physicsWrapper) $(H_hcCamera) $(H_hcLightSource) $(H_hcMatrix)
H_hcTime                    = ./extern/hcCore/engine/hcTime.h
H_input                     = ./engine/input.h
H_hcHyperbolic              = ./engine/math/hcHyperbolic.h
H_hcHypMaze                 = ./engine/hcHypMaze.h $(H_hcHyperbolic)
H_hcMazeChase               = ./engine/hcMazeChase.h $(H_hcHypMaze) $(H_hcHyperbolic)
H_fonthandler               = ./engine/fonthandler.h $(H_hcImage)
H_overlay                   = ./engine/overlay.h $(H_hcVec) $(H_hcScene2D) $(H_hcDObject2D) \
		$(H_fonthandler) $(H_hcImage) $(H_hcSet)
H_hcWindowState             = ./engine/hcWindowState.h
H_hcOrbit                   = ./engine/hcOrbit.h $(H_hcVec) $(H_hcMatrix) $(H_hcTime) \
		$(H_hcDFragment3D) $(H_hcTools)
H_hcSSObjects               = ./engine/hcSSObjects.h $(H_hcVec) $(H_hcTime) $(H_hcDObject3D) \
		$(H_hcCamera) $(H_hcOrbit) $(H_hcConstants) $(H_textureContainer)
H_hcStarSystem              = ./engine/hcStarSystem.h $(H_hcScene3D) $(H_hcSSObjects) $(H_hcCamera) \
		$(H_hcDObjectND) $(H_hcLightSource) $(H_hcSet) $(H_hcTime) $(H_input) $(H_hcConstants)
H_hcMenu                    = ./engine/hcMenu.h $(H_overlay) $(H_hcImage) $(H_fonthandler) \
		$(H_hcSet) $(H_hcVec) $(H_hcTools)
H_flares                    = ./src/flares.h $(H_hcTime) $(H_hcVec) $(H_hcDObject3D) \
		$(H_hcDFragment3D) $(H_hcImage) $(H_hcMenu)
H_imageStatistics           = ./engine/imageStatistics.h $(H_hcTools)
H_hcImageFITS               = ./engine/hcImageFITS.h $(H_hcImage) $(H_imageStatistics) $(H_hcTools)
H_enum                      = ./src/enum.h
H_carRotInfo                = ./src/carRotInfo.h $(H_hcTime) $(H_enum)
H_synPhotMagfield           = ./src/synPhotMagfield.h $(H_hcTime) $(H_hcImageFITS) $(H_carRotInfo) \
		$(H_enum)
H_grids                     = ./src/grids.h $(H_hcHostDevice) $(H_hcVec) $(H_hcMatrix)
H_sourceSurfShape           = ./src/sourceSurfShape.h $(H_hcDObject3D) $(H_grids) $(H_hcVec)
H_laplaceSolver             = ./src/laplaceSolver.h $(H_hcSet) $(H_hcImageFITS) $(H_grids) \
		$(H_sourceSurfShape)
H_magline                   = ./src/magline.h $(H_hcVec) $(H_grids)
H_pfssSolutionInfo          = ./src/pfssSolutionInfo.h $(H_enum) $(H_synPhotMagfield) $(H_hcTime)
H_hcSortedList              = ./extern/hcCore/engine/hcSortedList.h
H_instrument                = ./src/instrument.h $(H_hcSortedList) $(H_hcCamera) $(H_grids) \
		$(H_hcConstants) $(H_hcImage) $(H_hcImageFITS) $(H_hcProjection) $(H_hcTime) $(H_hcTools) \
		$(H_hcVec) $(H_enum)
H_magMapping                = ./src/magMapping.h $(H_magline) $(H_laplaceSolver) \
		$(H_pfssSolutionInfo) $(H_instrument) $(H_hcOrbit) $(H_hcImage) $(H_hcTime) $(H_hcVec)
H_footpointData             = ./src/footpointData.h $(H_enum) $(H_pfssSolutionInfo) \
		$(H_imageStatistics)
H_pfssSolution              = ./src/pfssSolution.h $(H_hcTools) $(H_synPhotMagfield) \
		$(H_laplaceSolver) $(H_magMapping) $(H_enum) $(H_pfssSolutionInfo) $(H_footpointData) $(H_hcImage) \
		$(H_hcImageFITS) $(H_hcOrbit) $(H_hcSortedList) $(H_hcTime) $(H_instrument)
H_DMagMapping               = ./src/DMagMapping.h $(H_magMapping) $(H_hcDObject3D) \
		$(H_laplaceSolver) $(H_pfssSolutionInfo)
H_DPFSSsolution             = ./src/DPFSSsolution.h $(H_hcSSObjects) $(H_pfssSolution) \
		$(H_DMagMapping) $(H_hcDFragment3D) $(H_laplaceSolver) $(H_sourceSurfShape)
H_DMagline                  = ./src/DMagline.h $(H_magline) $(H_hcDFragment3D) $(H_hcVec) \
		$(H_textureContainer)
H_helioMagfield             = ./src/helioMagfield.h $(H_hcSSObjects) $(H_DPFSSsolution) \
		$(H_carRotInfo) $(H_hcCamera) $(H_hcSet) $(H_hcTime) $(H_enum)
H_euv                       = ./src/euv.h $(H_hcImageFITS) $(H_hcSortedList) $(H_hcSSObjects) \
		$(H_hcStarSystem) $(H_DPFSSsolution) $(H_DMagMapping) $(H_helioMagfield) $(H_hcCamera) $(H_hcSet) \
		$(H_hcTime) $(H_carRotInfo) $(H_enum) $(H_pfssSolution)
H_hcProgress                = ./engine/hcProgress.h
H_hcTrajectory              = ./engine/hcTrajectory.h $(H_hcTime) $(H_hcDFragment3D) $(H_hcVec)
H_hcSpacecraft              = ./engine/hcSpacecraft.h $(H_hcCamera) $(H_hcTrajectory) $(H_hcSet) \
		$(H_enum) $(H_instrument) $(H_hcTime) $(H_hcVec) $(H_hcSSObjects)
H_interpMagField            = ./src/interpMagField.h $(H_hcStarSystem) $(H_hcMenu) $(H_hcSet) \
		$(H_flares) $(H_DPFSSsolution) $(H_DMagline) $(H_euv) $(H_hcImage) $(H_hcProgress) \
		$(H_hcSpacecraft) $(H_hcTime) $(H_hcVec) $(H_enum)
H_delaunayTriangulationUtils= ./src/delaunayTriangulationUtils.h $(H_hcVec) $(H_hcProjection)
H_delaunayVertex            = ./src/delaunayVertex.h $(H_delaunayTriangulationUtils) $(H_hcVec)
H_triangle                  = ./extern/triangle/triangle.h
H_wrTriangle                = ./src/wrTriangle.h $(H_triangle) $(H_delaunayTriangulationUtils) \
		$(H_delaunayVertex) $(H_hcSet)
H_delaunayTriangulationSpherical= ./src/delaunayTriangulationSpherical.h \
		$(H_delaunayTriangulationUtils) $(H_delaunayVertex) $(H_wrTriangle) $(H_hcProjection) $(H_hcSet) \
		$(H_hcVec) $(H_hcDObject3D)
H_hcDFragment5D             = ./engine/hcDFragment5D.h $(H_hcDFragmentND) $(H_hcDFragment4D) \
		$(H_hcProjection)
H_application               = ./engine/application.h $(H_hcMatrix) $(H_hcScene2D) $(H_hcScene3D) \
		$(H_hcDObject2D) $(H_hcSet) $(H_hcTime) $(H_input) $(H_hcMazeChase) $(H_overlay) \
		$(H_hcWindowState) $(H_hcConstants) $(H_interpMagField) $(H_delaunayTriangulationSpherical) \
		$(H_delaunayTriangulationUtils) $(H_hcCamera) $(H_hcDFragment2D) $(H_hcDFragment3D) \
		$(H_hcDFragment5D) $(H_hcLightSource) $(H_hcProjection) $(H_hcLine) $(H_hcVec) $(H_hcVecConstants)
H_applicationManager        = ./engine/applicationManager.h $(H_input)
H_commandLine               = ./engine/commandLine.h
H_drawfunc                  = ./engine/drawfunc.h $(H_hcScene2D) $(H_application) \
		$(H_applicationManager) $(H_input)
H_hcDObject4D               = ./engine/hcDObject4D.h $(H_hcDObjectND) $(H_hcDFragment4D)
H_hcEngine                  = ./engine/hcEngine.h $(H_hcWindowState)
H_hcCoordTransform          = ./engine/math/hcCoordTransform.h $(H_hcVec) $(H_hcTime)
H_hcFunction                = ./engine/math/hcFunction.h $(H_hcVec)
H_hcMath                    = ./engine/math/hcMath.h $(H_hcConstants)
H_shaders                   = ./engine/shaders.h
H_spice                     = ./engine/spice.h $(H_hcVec) $(H_hcTime)
H_testEnv                   = ./engine/testEnv.h $(H_hcVec)
H_hcGraph                   = ./extern/hcCore/engine/math/hcGraph.h $(H_hcSet)
H_hcCSP                     = ./extern/hcCore/engine/hcCSP.h $(H_hcGraph) $(H_hcSet)
H_SOIL                      = ./extern/soil/SOIL.h
H_image_DXT                 = ./extern/soil/image_DXT.h
H_image_helper              = ./extern/soil/image_helper.h
H_stb_image_aug             = ./extern/soil/stb_image_aug.h
H_stbi_DDS_aug              = ./extern/soil/stbi_DDS_aug.h
H_stbi_DDS_aug_c            = ./extern/soil/stbi_DDS_aug_c.h
H_swregimes                 = ./src/swregimes.h $(H_hcSortedList) $(H_hcTime) $(H_enum)
H_XuBorovskyCompare         = ./src/XuBorovskyCompare.h $(H_instrument) $(H_swregimes) \
		$(H_hcSortedList) $(H_hcTime) $(H_hcVec) $(H_enum)
H_cuda_interface            = ./src/cuda_interface.h $(H_hcHostDevice)
H_delaunayStereographic     = ./src/delaunayStereographic.h $(H_delaunayTriangulationSpherical) \
		$(H_delaunayTriangulationUtils) $(H_delaunayVertex)
H_ellipticalGrid            = ./src/ellipticalGrid.h $(H_hcVec) $(H_grids)
H_filenames                 = ./src/filenames.h $(H_enum) $(H_pfssSolutionInfo)
H_fluxtube                  = ./src/fluxtube.h $(H_hcDObject3D) $(H_hcSet) \
		$(H_delaunayTriangulationSpherical) $(H_grids) $(H_magline) $(H_hcVec) \
		$(H_delaunayTriangulationUtils) $(H_delaunayVertex)
H_instrumentsACE            = ./src/instrumentsACE.h $(H_instrument) $(H_hcTime) $(H_hcVec)
H_instrumentsSTEREO         = ./src/instrumentsSTEREO.h $(H_instrument) $(H_hcTime) $(H_hcVec)
H_instrumentsUlysses        = ./src/instrumentsUlysses.h $(H_instrument) $(H_hcTime) $(H_hcVec)
H_pfss                      = ./src/pfss.h $(H_hcFunction) $(H_hcScene3D) $(H_overlay) \
		$(H_synPhotMagfield) $(H_hcVec) $(H_hcConstants)
H_solarRotation             = ./src/solarRotation.h $(H_hcTime) $(H_hcConstants) $(H_hcVec)
H_visMagfield               = ./src/visMagfield.h $(H_overlay) $(H_hcSet) $(H_hcTime) $(H_input) \
		$(H_carRotInfo) $(H_helioMagfield) $(H_fluxtube) $(H_hcLightSource) $(H_hcScene3D) \
		$(H_delaunayTriangulationSpherical)

####### Files
		
OBJECTS       = main.o \
		hcVecConstants.o \
		drawfunc.o \
		input.o \
		applicationManager.o \
		hcEngine.o \
		hcWindowState.o \
		glDebug.o \
		shaders.o \
		hcHline.o \
		hcHyperbolic.o \
		hcHypMaze.o \
		hcMazeChase.o \
		hcCircle.o \
		hcSphere.o \
		hcCoordTransform.o \
		hcDObject2D.o \
		hcDObject3D.o \
		hcDObject4D.o \
		hcDObjectND.o \
		hcDFragment2D.o \
		hcDFragment3D.o \
		hcDFragment4D.o \
		hcDFragment5D.o \
		hcScene2D.o \
		hcScene3D.o \
		hcLightSource.o \
		hcProjection.o \
		hcCamera.o \
		textureContainer.o \
		hcFunction.o \
		hcCylinder.o \
		pfss.o \
		sourceSurfShape.o \
		application.o \
		overlay.o \
		hcRectangle.o \
		SOIL.o \
		stb_image_aug.o \
		image_helper.o \
		image_DXT.o \
		fonthandler.o \
		physicsWrapper.o \
		laplaceSolver.o \
		hcImage.o \
		hcImageFITS.o \
		synPhotMagfield.o\
		hcMenu.o \
		fluxtube.o \
		delaunayTriangulationUtils.o \
		delaunayVertex.o \
		delaunayTriangulationSpherical.o \
		hcNode.o \
		skeleton.o \
		hcGraph.o \
		hcCSP.o \
		visMagfield.o \
		hcPlane.o \
		hcTrajectory.o \
		hcTime.o \
		hcSSObjects.o \
		hcStarSystem.o \
		hcDrawOptions.o \
		wrTriangle.o \
		triangle.o \
		pfssSolution.o \
		pfssSolutionInfo.o \
		DPFSSsolution.o \
		pfssSolution_batches.o \
		carRotInfo.o \
		helioMagfield.o \
		interpMagField.o \
		hcVecVertexData.o \
		hcTools.o \
		hcSink.o \
		DMagMapping.o \
		DMagline.o \
		flares.o \
		magline.o \
		magMapping.o \
		euv.o \
		instrument.o \
		instrumentsACE.o \
		instrumentsSTEREO.o \
		instrumentsUlysses.o \
		hcSpacecraft.o \
		spice.o \
		swregimes.o \
		solarRotation.o \
		hcOrbit.o \
		footpointData.o \
		filenames.o \
		XuBorovskyCompare.o \
		imageStatistics.o \
		grids.o \
		ellipticalGrid.o
		
ifeq ($(CUDA), 1)
	CUDA_OBJECTS = cuda_interface_cuda.o \
		cuda_grids_cuda.o \
		cuda_laplaceSolver_cuda.o \
		testEnv.o \
		cuda_testEnv_cuda.o \
		hcVec.o \
		hcQuaternion.o\
		hcMatrix.o\
		hcLine.o		
else
	OBJECTS	+= hcVec.o \
		hcQuaternion.o\
		hcMatrix.o\
		testEnv.o \
		hcLine.o
endif

DST_DIR			= ./bin/
TEST_DIR		= ./tests/

# SANITIZE=1 builds a second variant of the project's own code, with AddressSanitizer and UBSan compiled in:
# every engine/ and src/ object and main.o into $(DST_DIR)asan/ (the rules below say $(OBJ_DIR)), the program
# as bin/hyperpac_asan, the tests as bin/test_<unit>_asan. Unchecked, and shared by both variants in $(DST_DIR):
# the bundled C libraries and what nvcc compiles when CUDA=1 (PLAIN_OBJECTS, CUDA_OBJECTS). float-cast-overflow is
# named because GCC's "undefined" leaves it out: a double too large for its integer type (hcOrbit's OR3).
ifeq ($(SANITIZE), 1)
SAN_FLAGS      := -fsanitize=address,undefined,float-cast-overflow -fno-omit-frame-pointer \
                  -fno-sanitize-recover=undefined,float-cast-overflow
SAN_SUFFIX     := _asan
OBJ_DIR        := $(DST_DIR)asan/
$(shell mkdir -p $(OBJ_DIR))
else
OBJ_DIR        := $(DST_DIR)
endif
$(shell mkdir -p $(DST_DIR))		# bin/ is not in git: a fresh clone has none

PLAIN_OBJECTS	= SOIL.o stb_image_aug.o image_helper.o image_DXT.o triangle.o \
		hcVec.o hcQuaternion.o hcMatrix.o hcLine.o testEnv.o
OBJECTS_IN_DIR 	= $(addprefix $(OBJ_DIR), $(filter-out $(PLAIN_OBJECTS), $(OBJECTS))) \
		$(addprefix $(DST_DIR), $(filter $(PLAIN_OBJECTS), $(OBJECTS)))
CUDAOBJ_IN_DIR 	= $(addprefix $(DST_DIR), $(CUDA_OBJECTS))
BINARY			= $(DST_DIR)$(strip $(TARGET))$(SAN_SUFFIX)

first: all

####### Build rules

all: $(TARGET)

ifeq ($(CUDA), 1)
$(TARGET):  $(OBJECTS_IN_DIR) $(CUDAOBJ_IN_DIR)
	$(NVCC) $(CUDAARCH) -Xcompiler -fPIC -dlink $(CUDAOBJ_IN_DIR) -o $(DST_DIR)cudalink.o
	$(LINK) $(LFLAGS) $(SAN_FLAGS) -o $(BINARY) $(OBJECTS_IN_DIR) $(CUDAOBJ_IN_DIR) $(DST_DIR)cudalink.o $(LIBS)
	@echo "hyperpac: built $(BINARY) WITH CUDA - PFSS solutions are computed on the GPU"
else
$(TARGET):  $(OBJECTS_IN_DIR) $(CUDAOBJ_IN_DIR)
	$(LINK) $(LFLAGS) $(SAN_FLAGS) -o $(BINARY) $(OBJECTS_IN_DIR) $(CUDAOBJ_IN_DIR) $(LIBS)
	@echo "hyperpac: built $(BINARY) WITHOUT CUDA - PFSS solutions are computed on the CPU (nvcc not found, or CUDA=0)"
	@echo "hyperpac: WARNING - on the CPU, a PFSS solution takes a very long time: possibly several hours a map"
endif

clean:
	-$(DEL_FILE) $(OBJECTS_IN_DIR) $(CUDAOBJ_IN_DIR) $(DST_DIR)cudalink.o
	-$(DEL_FILE) $(DST_DIR)test_* $(DST_DIR)testsupport_*
	-$(DEL_FILE) *~ core *.core
	-$(DEL_FILE) $(DST_DIR)$(TARGET) $(DST_DIR)$(strip $(TARGET))_asan
	-$(DEL_FILE) -r $(DST_DIR)asan

####### Tests
#
# One GoogleTest binary per tests/test_<unit>.cpp, linked against every project
# object except main.o (gtest_main supplies main) plus tests/support/*.cpp, the
# sources the tests share (none today: every global is defined in its own unit).
# Adding a test is adding a file.
#
#   make test                 build all test binaries into $(DST_DIR)
#   make check                build and run them; exit status 1 if any fails
#   make check SANITIZE=1     the same with AddressSanitizer + UBSan compiled into the
#   make check-asan           tests (bin/test_<unit>_asan) and into the code they test:
#                             the engine/ and src/ objects are built a second time into
#                             bin/asan/ (see OBJ_DIR above). Unchecked: the bundled C
#                             libraries and what nvcc compiles (PLAIN_OBJECTS, CUDA)
#   make SANITIZE=1           bin/hyperpac_asan, the program with the checks; run it from
#                             bin/ with ASAN_OPTIONS=protect_shadow_gap=0:detect_leaks=0
#   bin/test_hcSet --gtest_filter='hcSet.*'      one binary, one suite
#
# The project objects must exist (make all); `make check` builds them if needed.

TEST_SRCS      := $(wildcard $(TEST_DIR)test_*.cpp)
ifneq ($(CUDA), 1)
# without CUDA: the tests that call the CUDA runtime themselves are left out (their units' CPU parts with them)
TEST_SRCS      := $(filter-out $(addprefix $(TEST_DIR)test_,cuda_interface.cpp grids.cpp laplaceSolver.cpp \
                    testEnv.cpp pfssSolution.cpp),$(TEST_SRCS))
endif
TEST_SUPPORT   := $(wildcard $(TEST_DIR)support/*.cpp)
TEST_HEADERS   := $(wildcard ./engine/*.h ./engine/math/*.h ./src/*.h ./extern/hcCore/engine/*.h ./extern/hcCore/engine/math/*.h)
GTEST_CFLAGS   := $(shell pkg-config --cflags gtest 2>/dev/null)
GTEST_LIBS     := $(shell pkg-config --libs gtest_main gtest 2>/dev/null || echo -lgtest_main -lgtest) -lpthread
LIB_OBJECTS    := $(filter-out $(OBJ_DIR)main.o,$(OBJECTS_IN_DIR)) $(CUDAOBJ_IN_DIR)
TEST_CXXFLAGS  := $(CXXFLAGS) $(GTEST_CFLAGS) $(SAN_FLAGS)
TEST_LFLAGS    := $(LFLAGS) $(SAN_FLAGS)
TEST_BINS      := $(patsubst $(TEST_DIR)test_%.cpp,$(DST_DIR)test_%$(SAN_SUFFIX),$(TEST_SRCS))
TEST_SUPPORT_O := $(patsubst $(TEST_DIR)support/%.cpp,$(DST_DIR)testsupport_%$(SAN_SUFFIX).o,$(TEST_SUPPORT))

ifeq ($(CUDA), 1)
$(DST_DIR)cudalink.o: $(CUDAOBJ_IN_DIR)
	$(NVCC) $(CUDAARCH) -Xcompiler -fPIC -dlink $(CUDAOBJ_IN_DIR) -o $@
TEST_LINK_OBJS := $(LIB_OBJECTS) $(DST_DIR)cudalink.o
else
TEST_LINK_OBJS := $(LIB_OBJECTS)
endif

$(DST_DIR)test_%$(SAN_SUFFIX).o: $(TEST_DIR)test_%.cpp $(TEST_HEADERS)
	$(CXX) $(TEST_CXXFLAGS) $(INCPATH) -c -o $@ $<

# tests/support/*.cpp: sources the tests share
$(DST_DIR)testsupport_%$(SAN_SUFFIX).o: $(TEST_DIR)support/%.cpp $(TEST_HEADERS)
	$(CXX) $(TEST_CXXFLAGS) $(INCPATH) -c -o $@ $<

$(DST_DIR)test_%$(SAN_SUFFIX): $(DST_DIR)test_%$(SAN_SUFFIX).o $(TEST_SUPPORT_O) $(TEST_LINK_OBJS)
	$(LINK) $(TEST_LFLAGS) -o $@ $< $(TEST_SUPPORT_O) $(TEST_LINK_OBJS) $(LIBS) $(GTEST_LIBS)

.PHONY: test check check-asan
test: $(TEST_BINS)

# Tests run with $(DST_DIR) as working directory, like the program: project globals
# resolve ../data/ at start-up (src/interpMagField.cpp:204 loads a font statically).
check: test
	@status=0; \
	for t in $(TEST_BINS); do \
		echo "== $$t"; \
		( cd $(DST_DIR) && ASAN_OPTIONS=protect_shadow_gap=0:detect_leaks=1 LSAN_OPTIONS=suppressions=$(abspath $(TEST_DIR))/sanitizer.supp UBSAN_OPTIONS=print_stacktrace=1 ./$$(basename $$t) --gtest_color=yes ) || status=1; \
	done; \
	exit $$status

check-asan:
	$(MAKE) check SANITIZE=1

# the Doxygen pages, in documentation/html; their version number is the Makefile's (PROJECT_NUMBER reads it)
.PHONY: doc
doc:
	cd documentation && HYPERPAC_VERSION=$(VERSION) doxygen Doxyfile

$(DST_DIR)cuda_interface_cuda.o: ./src/cuda_interface.cu $(H_cuda_interface)
	$(NVCC) $(NVCCFLAGS) $(INCPATH) -c -o $(DST_DIR)cuda_interface_cuda.o ./src/cuda_interface.cu

$(DST_DIR)cuda_grids_cuda.o: ./src/cuda_grids.cu $(H_grids) $(H_cuda_interface) $(H_hcTools)
	$(NVCC) $(NVCCFLAGS) $(INCPATH) -c -o $(DST_DIR)cuda_grids_cuda.o ./src/cuda_grids.cu	 
	
$(DST_DIR)cuda_laplaceSolver_cuda.o: ./src/cuda_laplaceSolver.cu $(H_cuda_interface) \
		$(H_laplaceSolver) $(H_ellipticalGrid) $(H_hcImage) $(H_hcConstants) $(H_hcImageFITS) \
		$(H_hcProgress) $(H_hcTools) $(H_hcVec)
	$(NVCC) $(NVCCFLAGS) $(INCPATH) -c -o $(DST_DIR)cuda_laplaceSolver_cuda.o ./src/cuda_laplaceSolver.cu
	
$(DST_DIR)cuda_testEnv_cuda.o: ./engine/cuda_testEnv.cu $(H_testEnv) $(H_cuda_interface) $(H_hcVec) \
		$(H_hcTools)
	$(NVCC) $(NVCCFLAGS) $(INCPATH) -c -o $(DST_DIR)cuda_testEnv_cuda.o ./engine/cuda_testEnv.cu

####### Compile

$(OBJ_DIR)main.o: ./main.cpp $(H_hcEngine) $(H_commandLine) $(H_drawfunc) $(H_hcMenu) \
		$(H_hcProgress) $(H_hcTools) $(H_overlay) $(H_shaders) $(H_spice) $(H_carRotInfo) $(H_DMagline) \
		$(H_filenames) $(H_helioMagfield) $(H_magline) $(H_cuda_interface)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)main.o ./main.cpp

$(OBJ_DIR)drawfunc.o: ./engine/drawfunc.cpp $(H_drawfunc) $(H_hcEngine) $(H_hcWindowState) \
		$(H_glDebug) $(H_hcTools) $(H_hcMenu) $(H_overlay) $(H_application) $(H_shaders)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)drawfunc.o ./engine/drawfunc.cpp

$(OBJ_DIR)input.o: ./engine/input.cpp $(H_input)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)input.o ./engine/input.cpp

$(OBJ_DIR)applicationManager.o: ./engine/applicationManager.cpp $(H_applicationManager) \
		$(H_application)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)applicationManager.o ./engine/applicationManager.cpp

$(OBJ_DIR)hcEngine.o: ./engine/hcEngine.cpp $(H_hcEngine) $(H_hcTools)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcEngine.o ./engine/hcEngine.cpp
	
$(OBJ_DIR)glDebug.o: ./engine/glDebug.cpp $(H_glDebug)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)glDebug.o ./engine/glDebug.cpp
	
$(OBJ_DIR)hcWindowState.o: ./engine/hcWindowState.cpp $(H_hcWindowState) $(H_hcTools)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcWindowState.o ./engine/hcWindowState.cpp
	
$(OBJ_DIR)hcVecConstants.o: ./engine/math/hcVecConstants.cpp $(H_hcVecConstants)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcVecConstants.o ./engine/math/hcVecConstants.cpp

$(OBJ_DIR)shaders.o: ./engine/shaders.cpp $(H_shaders) $(H_hcTools)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)shaders.o ./engine/shaders.cpp
	
$(OBJ_DIR)instrument.o: ./src/instrument.cpp $(H_instrument) $(H_hcSpacecraft) $(H_magline) \
		$(H_ellipticalGrid)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)instrument.o ./src/instrument.cpp
	
$(OBJ_DIR)instrumentsACE.o: ./src/instrumentsACE.cpp $(H_instrumentsACE) $(H_hcCoordTransform)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)instrumentsACE.o ./src/instrumentsACE.cpp
	
$(OBJ_DIR)instrumentsSTEREO.o: ./src/instrumentsSTEREO.cpp $(H_instrumentsSTEREO) \
		$(H_hcCoordTransform)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)instrumentsSTEREO.o ./src/instrumentsSTEREO.cpp
	
$(OBJ_DIR)instrumentsUlysses.o: ./src/instrumentsUlysses.cpp $(H_instrumentsUlysses) \
		$(H_hcCoordTransform)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)instrumentsUlysses.o ./src/instrumentsUlysses.cpp

	

$(DST_DIR)hcVec.o: ./engine/math/hcVec.cpp $(H_hcVec) $(H_hcMatrix) $(H_hcConstants) $(H_hcMath)
ifeq ($(CUDA), 1)
	$(NVCC) $(NVCCFLAGS) $(INCPATH) -c -o $(DST_DIR)hcVec.o ./engine/math/hcVec.cpp
else
	$(CXX) $(CXXFLAGS) $(INCPATH) -c -o $(DST_DIR)hcVec.o ./engine/math/hcVec.cpp
endif

$(DST_DIR)hcMatrix.o: ./engine/math/hcMatrix.cpp $(H_hcVec) $(H_hcMatrix) $(H_hcConstants) \
		$(H_hcQuaternion)
ifeq ($(CUDA), 1)
	$(NVCC) $(NVCCFLAGS) $(INCPATH) -c -o $(DST_DIR)hcMatrix.o ./engine/math/hcMatrix.cpp
else
	$(CXX) $(CXXFLAGS) $(INCPATH) -c -o $(DST_DIR)hcMatrix.o ./engine/math/hcMatrix.cpp
endif
	

$(DST_DIR)hcLine.o: ./engine/math/hcLine.cpp $(H_hcLine) $(H_hcVec) $(H_hcSphere)
ifeq ($(CUDA), 1)
	$(NVCC) $(NVCCFLAGS) $(INCPATH) -c -o $(DST_DIR)hcLine.o ./engine/math/hcLine.cpp
else
	$(CXX) $(CXXFLAGS) $(INCPATH) -c -o $(DST_DIR)hcLine.o ./engine/math/hcLine.cpp
endif

$(OBJ_DIR)hcHline.o: ./engine/math/hcHline.cpp $(H_hcHline) $(H_hcConstants) $(H_hcTools)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcHline.o ./engine/math/hcHline.cpp

$(OBJ_DIR)hcHyperbolic.o: ./engine/math/hcHyperbolic.cpp $(H_hcHyperbolic)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcHyperbolic.o ./engine/math/hcHyperbolic.cpp

$(OBJ_DIR)hcHypMaze.o: ./engine/hcHypMaze.cpp $(H_hcHypMaze) $(H_hcConstants) $(H_hcTools)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcHypMaze.o ./engine/hcHypMaze.cpp

$(OBJ_DIR)hcMazeChase.o: ./engine/hcMazeChase.cpp $(H_hcMazeChase) $(H_hcConstants)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcMazeChase.o ./engine/hcMazeChase.cpp

$(OBJ_DIR)hcCircle.o: ./engine/math/hcCircle.cpp $(H_hcCircle)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcCircle.o ./engine/math/hcCircle.cpp

$(OBJ_DIR)hcSphere.o: ./engine/math/hcSphere.cpp $(H_hcSphere)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcSphere.o ./engine/math/hcSphere.cpp
	
$(OBJ_DIR)hcCoordTransform.o: ./engine/math/hcCoordTransform.cpp $(H_hcCoordTransform) $(H_hcTime) \
		$(H_hcConstants) $(H_hcMatrix) $(H_spice)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcCoordTransform.o ./engine/math/hcCoordTransform.cpp
	
$(OBJ_DIR)hcDObject2D.o: ./engine/hcDObject2D.cpp $(H_hcDObject2D)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcDObject2D.o ./engine/hcDObject2D.cpp

$(OBJ_DIR)hcDObject3D.o: ./engine/hcDObject3D.cpp $(H_hcDObject3D)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcDObject3D.o ./engine/hcDObject3D.cpp
	
$(OBJ_DIR)hcDObjectND.o: ./engine/hcDObjectND.cpp $(H_hcDObjectND) $(H_hcTools)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcDObjectND.o ./engine/hcDObjectND.cpp
	
$(OBJ_DIR)hcDFragment2D.o: ./engine/hcDFragment2D.cpp $(H_hcDFragment2D) $(H_hcCircle) \
		$(H_hcDrawOptions) $(H_hcWindowState) $(H_hcConstants) $(H_hcTools) $(H_hcVec)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcDFragment2D.o ./engine/hcDFragment2D.cpp
	
$(OBJ_DIR)hcDFragment3D.o: ./engine/hcDFragment3D.cpp $(H_hcDFragment3D) $(H_hcDObjectND) \
		$(H_hcPlane) $(H_hcCylinder) $(H_glDebug) $(H_hcConstants) $(H_hcCamera) $(H_hcTools) \
		$(H_hcMatrix) $(H_hcVec)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcDFragment3D.o ./engine/hcDFragment3D.cpp
	
$(OBJ_DIR)hcDFragment4D.o: ./engine/hcDFragment4D.cpp $(H_hcDFragment4D) $(H_hcDObjectND)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcDFragment4D.o ./engine/hcDFragment4D.cpp

$(OBJ_DIR)hcDFragment5D.o: ./engine/hcDFragment5D.cpp $(H_hcDFragment5D) $(H_hcDObjectND) \
		$(H_hcTools)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcDFragment5D.o ./engine/hcDFragment5D.cpp

$(OBJ_DIR)hcScene2D.o: ./engine/hcScene2D.cpp $(H_hcScene2D) $(H_hcVec)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcScene2D.o ./engine/hcScene2D.cpp

$(OBJ_DIR)hcScene3D.o: ./engine/hcScene3D.cpp $(H_hcScene3D) $(H_hcDObject3D) $(H_hcWindowState) \
		$(H_glDebug) $(H_hcCamera) $(H_hcLightSource) $(H_hcTools) $(H_hcMatrix) $(H_hcVec)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcScene3D.o ./engine/hcScene3D.cpp
	
$(OBJ_DIR)hcLightSource.o: ./engine/hcLightSource.cpp $(H_hcLightSource)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcLightSource.o ./engine/hcLightSource.cpp

$(OBJ_DIR)hcProjection.o: ./engine/hcProjection.cpp $(H_hcProjection) $(H_hcWindowState) $(H_hcVec) \
		$(H_hcVecConstants) $(H_hcConstants) $(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcProjection.o ./engine/hcProjection.cpp

$(OBJ_DIR)hcCamera.o: ./engine/hcCamera.cpp $(H_hcCamera) $(H_hcWindowState) $(H_hcProjection) \
		$(H_hcMatrix) $(H_hcVec) $(H_hcVecConstants)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcCamera.o ./engine/hcCamera.cpp

$(OBJ_DIR)textureContainer.o: ./engine/textureContainer.cpp $(H_textureContainer) $(H_glDebug) \
		$(H_hcTools) $(H_hcImageFITS) $(H_SOIL) $(H_hcConstants)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)textureContainer.o ./engine/textureContainer.cpp

$(OBJ_DIR)hcFunction.o: ./engine/math/hcFunction.cpp $(H_hcFunction) $(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcFunction.o ./engine/math/hcFunction.cpp

$(OBJ_DIR)hcCylinder.o: ./engine/math/hcCylinder.cpp $(H_hcCylinder)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcCylinder.o ./engine/math/hcCylinder.cpp

$(OBJ_DIR)grids.o: ./src/grids.cpp $(H_grids) $(H_ellipticalGrid) $(H_pfss) $(H_hcConstants) \
		$(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)grids.o ./src/grids.cpp

$(OBJ_DIR)ellipticalGrid.o: ./src/ellipticalGrid.cpp $(H_ellipticalGrid) $(H_magMapping) \
		$(H_hcConstants) $(H_hcTools) $(H_hcMatrix)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)ellipticalGrid.o ./src/ellipticalGrid.cpp

$(OBJ_DIR)pfss.o: ./src/pfss.cpp $(H_hcImageFITS) $(H_pfss) $(H_hcWindowState) $(H_hcVecConstants)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)pfss.o ./src/pfss.cpp
	
$(OBJ_DIR)sourceSurfShape.o: ./src/sourceSurfShape.cpp $(H_sourceSurfShape)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)sourceSurfShape.o ./src/sourceSurfShape.cpp
	
$(OBJ_DIR)magMapping.o: ./src/magMapping.cpp $(H_magMapping) $(H_ellipticalGrid) $(H_filenames) \
		$(H_hcImage) $(H_hcProgress) $(H_hcTime) $(H_hcCoordTransform)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)magMapping.o ./src/magMapping.cpp
	
$(OBJ_DIR)carRotInfo.o: ./src/carRotInfo.cpp $(H_carRotInfo) $(H_filenames) $(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)carRotInfo.o ./src/carRotInfo.cpp
	
$(OBJ_DIR)helioMagfield.o: ./src/helioMagfield.cpp $(H_helioMagfield) $(H_filenames) $(H_hcProgress)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)helioMagfield.o ./src/helioMagfield.cpp
	
$(OBJ_DIR)interpMagField.o: ./src/interpMagField.cpp $(H_interpMagField) $(H_helioMagfield) \
		$(H_DMagline) $(H_euv) $(H_instrumentsUlysses) $(H_instrumentsACE) $(H_instrumentsSTEREO) \
		$(H_filenames) $(H_XuBorovskyCompare) $(H_hcCoordTransform) $(H_glDebug) $(H_hcConstants) \
		$(H_hcProgress) $(H_solarRotation) $(H_hcTools) $(H_hcVec) $(H_hcImage) $(H_swregimes) $(H_hcMath)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)interpMagField.o ./src/interpMagField.cpp
	
$(OBJ_DIR)hcDObject4D.o: ./engine/hcDObject4D.cpp $(H_hcDObject4D)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcDObject4D.o ./engine/hcDObject4D.cpp

$(OBJ_DIR)application.o: ./engine/application.cpp $(H_hcMatrix) $(H_application) $(H_hcConstants) \
		$(H_hcVec) $(H_hcVecConstants) $(H_hcImageFITS) $(H_helioMagfield)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)application.o ./engine/application.cpp

$(OBJ_DIR)synPhotMagfield.o: ./src/synPhotMagfield.cpp $(H_synPhotMagfield) $(H_carRotInfo) \
		$(H_filenames) $(H_hcCamera) $(H_hcMatrix) $(H_hcConstants) $(H_grids)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)synPhotMagfield.o ./src/synPhotMagfield.cpp

$(OBJ_DIR)overlay.o: ./engine/overlay.cpp $(H_overlay) $(H_hcWindowState) $(H_hcMatrix) $(H_hcVec) \
		$(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)overlay.o ./engine/overlay.cpp

$(OBJ_DIR)hcRectangle.o: ./engine/math/hcRectangle.cpp $(H_hcRectangle)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcRectangle.o ./engine/math/hcRectangle.cpp

$(DST_DIR)SOIL.o: ./extern/soil/SOIL.c $(H_SOIL) $(H_stb_image_aug) $(H_image_helper) $(H_image_DXT)
	$(CC) -c $(CFLAGS) $(INCPATH) -o $(DST_DIR)SOIL.o ./extern/soil/SOIL.c

$(DST_DIR)stb_image_aug.o: ./extern/soil/stb_image_aug.c $(H_stb_image_aug) $(H_stbi_DDS_aug) \
		$(H_stbi_DDS_aug_c)
	$(CC) -c $(CFLAGS) $(INCPATH) -o $(DST_DIR)stb_image_aug.o ./extern/soil/stb_image_aug.c

$(DST_DIR)image_helper.o: ./extern/soil/image_helper.c $(H_image_helper)
	$(CC) -c $(CFLAGS) $(INCPATH) -o $(DST_DIR)image_helper.o ./extern/soil/image_helper.c

$(DST_DIR)image_DXT.o: ./extern/soil/image_DXT.c $(H_image_DXT)
	$(CC) -c $(CFLAGS) $(INCPATH) -o $(DST_DIR)image_DXT.o ./extern/soil/image_DXT.c

$(OBJ_DIR)fonthandler.o: ./engine/fonthandler.cpp $(H_fonthandler) $(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)fonthandler.o ./engine/fonthandler.cpp

$(OBJ_DIR)physicsWrapper.o: ./engine/physicsWrapper.cpp $(H_physicsWrapper)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)physicsWrapper.o ./engine/physicsWrapper.cpp

$(OBJ_DIR)laplaceSolver.o: ./src/laplaceSolver.cpp $(H_laplaceSolver) $(H_ellipticalGrid) \
		$(H_hcImageFITS) $(H_hcImage) $(H_hcProgress) $(H_hcTime)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)laplaceSolver.o ./src/laplaceSolver.cpp

$(OBJ_DIR)hcImage.o: ./engine/hcImage.cpp $(H_hcImage) $(H_SOIL) $(H_hcConstants)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcImage.o ./engine/hcImage.cpp
	
	
$(OBJ_DIR)hcImageFITS.o: ./engine/hcImageFITS.cpp $(H_hcImageFITS) $(H_hcConstants) $(H_SOIL)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcImageFITS.o ./engine/hcImageFITS.cpp

$(OBJ_DIR)hcMenu.o: ./engine/hcMenu.cpp $(H_hcMenu) $(H_hcWindowState) $(H_hcTools) $(H_hcVec) \
		$(H_hcImage)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcMenu.o ./engine/hcMenu.cpp

$(OBJ_DIR)fluxtube.o: ./src/fluxtube.cpp $(H_fluxtube) $(H_DMagline) $(H_hcConstants) \
		$(H_delaunayTriangulationUtils) $(H_hcTools) $(H_hcVec) $(H_hcFunction)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)fluxtube.o ./src/fluxtube.cpp

$(OBJ_DIR)delaunayTriangulationUtils.o: ./src/delaunayTriangulationUtils.cpp \
		$(H_delaunayTriangulationUtils) $(H_DMagline) $(H_hcConstants) $(H_hcTools) $(H_hcFunction) \
		$(H_hcMatrix) $(H_hcPlane) $(H_hcVec)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)delaunayTriangulationUtils.o ./src/delaunayTriangulationUtils.cpp

$(OBJ_DIR)delaunayVertex.o: ./src/delaunayVertex.cpp $(H_delaunayVertex) $(H_hcTools) \
		$(H_hcFunction) $(H_delaunayTriangulationUtils) $(H_hcVec)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)delaunayVertex.o ./src/delaunayVertex.cpp

$(OBJ_DIR)delaunayTriangulationSpherical.o: ./src/delaunayTriangulationSpherical.cpp $(H_hcFunction) \
		$(H_delaunayTriangulationSpherical) $(H_delaunayVertex) $(H_hcDObject3D) $(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)delaunayTriangulationSpherical.o ./src/delaunayTriangulationSpherical.cpp

$(OBJ_DIR)hcNode.o: ./engine/hcNode.cpp $(H_hcNode) $(H_hcTools) $(H_hcGraph)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcNode.o ./engine/hcNode.cpp

$(OBJ_DIR)skeleton.o: ./engine/skeleton.cpp $(H_skeleton)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)skeleton.o ./engine/skeleton.cpp

$(OBJ_DIR)hcGraph.o: ./extern/hcCore/engine/math/hcGraph.cpp $(H_hcGraph)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcGraph.o ./extern/hcCore/engine/math/hcGraph.cpp

$(OBJ_DIR)hcCSP.o: ./extern/hcCore/engine/hcCSP.cpp $(H_hcCSP) $(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcCSP.o ./extern/hcCore/engine/hcCSP.cpp

$(DST_DIR)testEnv.o: ./engine/testEnv.cpp $(H_testEnv) $(H_hcNode) $(H_hcCSP) $(H_hcTime) \
		$(H_hcProjection) $(H_hcLine) $(H_hcSphere) $(H_carRotInfo) $(H_hcConstants) $(H_hcOrbit) \
		$(H_hcGraph) $(H_hcPlane)
	$(CXX) -c $(CXXFLAGS) $(INCPATH) -o $(DST_DIR)testEnv.o ./engine/testEnv.cpp

$(OBJ_DIR)visMagfield.o: ./src/visMagfield.cpp $(H_hcTime) $(H_hcImage) $(H_visMagfield) \
		$(H_DMagline) $(H_hcVecConstants)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)visMagfield.o ./src/visMagfield.cpp

$(OBJ_DIR)hcPlane.o: ./engine/math/hcPlane.cpp $(H_hcPlane) $(H_hcLine) $(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcPlane.o ./engine/math/hcPlane.cpp

$(OBJ_DIR)hcTrajectory.o: ./engine/hcTrajectory.cpp $(H_hcCoordTransform) $(H_hcTrajectory) \
		$(H_hcConstants) $(H_hcTools) $(H_spice)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcTrajectory.o ./engine/hcTrajectory.cpp

$(OBJ_DIR)hcTime.o: ./extern/hcCore/engine/hcTime.cpp $(H_hcTime) $(H_hcConstants) $(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcTime.o ./extern/hcCore/engine/hcTime.cpp
	
$(OBJ_DIR)hcSSObjects.o: ./engine/hcSSObjects.cpp $(H_hcSSObjects) $(H_solarRotation)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcSSObjects.o ./engine/hcSSObjects.cpp 
	
$(OBJ_DIR)hcStarSystem.o: ./engine/hcStarSystem.cpp $(H_hcStarSystem) $(H_hcTools) \
		$(H_hcVecConstants)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcStarSystem.o ./engine/hcStarSystem.cpp
	
$(OBJ_DIR)hcDrawOptions.o: ./engine/hcDrawOptions.cpp $(H_hcDrawOptions) $(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcDrawOptions.o ./engine/hcDrawOptions.cpp

$(OBJ_DIR)magline.o: ./src/magline.cpp $(H_magline) $(H_ellipticalGrid) $(H_hcConstants) \
		$(H_hcTools) $(H_hcFunction) $(H_hcLine) $(H_hcSphere)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)magline.o ./src/magline.cpp
	
$(OBJ_DIR)pfssSolution.o: ./src/pfssSolution.cpp $(H_pfssSolution) $(H_pfss) $(H_ellipticalGrid) \
		$(H_filenames) $(H_hcProgress) $(H_euv)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)pfssSolution.o ./src/pfssSolution.cpp
	
$(OBJ_DIR)pfssSolutionInfo.o: ./src/pfssSolutionInfo.cpp $(H_pfssSolutionInfo) $(H_hcConstants)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)pfssSolutionInfo.o ./src/pfssSolutionInfo.cpp
	
$(OBJ_DIR)pfssSolution_batches.o: ./src/pfssSolution_batches.cpp $(H_pfssSolution) $(H_filenames) \
		$(H_hcTools) $(H_hcConstants) $(H_hcImageFITS) $(H_hcProgress) $(H_hcTime) $(H_hcVec) $(H_enum) \
		$(H_pfss) $(H_pfssSolutionInfo)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)pfssSolution_batches.o ./src/pfssSolution_batches.cpp
	
$(DST_DIR)triangle.o: ./extern/triangle/triangle.c $(H_triangle)
	$(CC) -c $(CXXFLAGS) $(INCPATH) -DTRILIBRARY -o $(DST_DIR)triangle.o ./extern/triangle/triangle.c
	
$(OBJ_DIR)wrTriangle.o: ./src/wrTriangle.cpp $(H_wrTriangle) $(H_delaunayTriangulationUtils) \
		$(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)wrTriangle.o ./src/wrTriangle.cpp 
	
$(OBJ_DIR)hcVecVertexData.o: ./engine/hcVecVertexData.cpp $(H_hcVecVertexData) $(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcVecVertexData.o ./engine/hcVecVertexData.cpp 
	
$(DST_DIR)hcQuaternion.o: ./engine/hcQuaternion.cpp $(H_hcQuaternion) $(H_hcMatrix)
ifeq ($(CUDA), 1)
	$(NVCC) $(NVCCFLAGS) $(INCPATH) -c -o $(DST_DIR)hcQuaternion.o ./engine/hcQuaternion.cpp
else
	$(CXX) $(CXXFLAGS) $(INCPATH) -c -o $(DST_DIR)hcQuaternion.o ./engine/hcQuaternion.cpp
endif
	
$(OBJ_DIR)hcTools.o: ./extern/hcCore/engine/hcTools.cpp $(H_hcTools) $(H_hcTime) $(H_hcConstants)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcTools.o ./extern/hcCore/engine/hcTools.cpp
	
$(OBJ_DIR)hcSink.o: ./extern/hcCore/engine/hcSink.cpp $(H_hcSink)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcSink.o ./extern/hcCore/engine/hcSink.cpp
	
$(OBJ_DIR)DMagMapping.o: ./src/DMagMapping.cpp $(H_DMagMapping) $(H_DMagline)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)DMagMapping.o ./src/DMagMapping.cpp  
	
$(OBJ_DIR)DPFSSsolution.o: ./src/DPFSSsolution.cpp $(H_DPFSSsolution) $(H_filenames) $(H_hcProgress)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)DPFSSsolution.o ./src/DPFSSsolution.cpp  
	
$(OBJ_DIR)DMagline.o: ./src/DMagline.cpp $(H_DMagline) $(H_hcTools)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)DMagline.o ./src/DMagline.cpp  
	
$(OBJ_DIR)flares.o: ./src/flares.cpp $(H_flares) $(H_hcConstants) $(H_hcTools) $(H_hcMatrix) \
		$(H_hcMath)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)flares.o ./src/flares.cpp  
	
$(OBJ_DIR)euv.o: ./src/euv.cpp $(H_euv)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)euv.o ./src/euv.cpp  
	
$(OBJ_DIR)hcSpacecraft.o: ./engine/hcSpacecraft.cpp $(H_hcSpacecraft)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)hcSpacecraft.o ./engine/hcSpacecraft.cpp 
	
$(OBJ_DIR)spice.o: ./engine/spice.cpp $(H_spice) $(H_hcTime) $(H_hcTools) $(H_hcVec)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)spice.o ./engine/spice.cpp
	
$(OBJ_DIR)solarRotation.o: ./src/solarRotation.cpp $(H_solarRotation) $(H_hcConstants) $(H_hcTools) \
		$(H_hcMath) $(H_hcCoordTransform)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)solarRotation.o ./src/solarRotation.cpp

$(OBJ_DIR)swregimes.o: ./src/swregimes.cpp $(H_swregimes) $(H_hcTools)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)swregimes.o ./src/swregimes.cpp
	
$(OBJ_DIR)hcOrbit.o: ./engine/hcOrbit.cpp $(H_hcOrbit) $(H_hcCoordTransform) $(H_hcConstants) \
		$(H_hcTools) $(H_hcMath)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)hcOrbit.o ./engine/hcOrbit.cpp
	
$(OBJ_DIR)footpointData.o: ./src/footpointData.cpp $(H_footpointData) $(H_hcSortedList) \
		$(H_hcConstants) $(H_hcTools)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)footpointData.o ./src/footpointData.cpp
	
$(OBJ_DIR)filenames.o: ./src/filenames.cpp $(H_filenames) $(H_hcConstants) $(H_hcTime) $(H_hcTools)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)filenames.o ./src/filenames.cpp
	
$(OBJ_DIR)XuBorovskyCompare.o: ./src/XuBorovskyCompare.cpp $(H_XuBorovskyCompare) $(H_filenames) \
		$(H_pfssSolution) $(H_instrumentsACE) $(H_pfssSolutionInfo) $(H_ellipticalGrid) $(H_solarRotation) \
		$(H_hcCoordTransform) $(H_hcSpacecraft)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -c -o $(OBJ_DIR)XuBorovskyCompare.o ./src/XuBorovskyCompare.cpp
	
$(OBJ_DIR)imageStatistics.o: ./engine/imageStatistics.cpp $(H_imageStatistics)
	$(CXX) -c $(CXXFLAGS) $(SAN_FLAGS) $(INCPATH) -o $(OBJ_DIR)imageStatistics.o ./engine/imageStatistics.cpp
	


####### Install

install:   FORCE

uninstall:   FORCE

FORCE:
