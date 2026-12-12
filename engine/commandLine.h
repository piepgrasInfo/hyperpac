#ifndef COMMANDLINE_H
#define COMMANDLINE_H

/*!	\file
 * 	\brief the program's command line: which scene shows first, or computing without a window
 *
 * 	main() parses its arguments with parseCommandLine() and prints usage() for \c --help or an argument it does not
 * 	know. Header only, the standard library only.
 */

#include <charconv>
#include <string>
#include <string_view>
#include <system_error>

/*!	\brief what the command line asks for	*/
struct CommandLine{
	int scene		= -1;		/*!< \brief the scene shown first, from 0; -1: the program's default			*/
	bool compute	= false;	/*!< \brief compute the PFSS solutions without a window, then end				*/
	bool help		= false;	/*!< \brief print the usage and end											*/
	std::string error;			/*!< \brief what is wrong with the arguments; empty when nothing is			*/
};

/*!	\brief the usage text
 * 	\param	program	the program's name, as it was called
 * 	\return	the lines \c --help prints
 */
[[nodiscard]] inline std::string usage(const std::string &program)
{
	return "usage: " + program + " [--scene N] [--compute] [--help]\n"
		   "  --scene N   show scene N first: 0 the 2D test, 1 the 3D/4D/5D test objects, 2 the solar system with the\n"
		   "              Sun's PFSS magnetic field (the default), 3 the spherical Delaunay triangulation\n"
		   "  --compute   compute the PFSS solutions of the magnetograms in ../data/PFSS/input/ without a window,\n"
		   "              then end; what is computed already is kept\n"
		   "  --help      this text\n"
		   "Run it from bin/: the data is ../data, the configuration ../config. In the window, F1 lists the scenes.\n";
}

/*!	\brief parses the program's arguments
 * 	\param	argc	main()'s
 * 	\param	argv	main()'s: argv[0] is skipped
 * 	\return	what they ask for; \c error says the first argument that is unknown, or a scene that is no number from
 * 			0 on - the rest is then not to be relied on
 */
[[nodiscard]] inline CommandLine parseCommandLine(int argc, const char *const *argv)
{
	CommandLine line;
	for(int i=1; i<argc; ++i)
	{
		const std::string_view arg = argv[i];
		if(arg == "--help" || arg == "-h")
			line.help = true;
		else if(arg == "--compute")
			line.compute = true;
		else if(arg == "--scene")
		{
			if(i + 1 >= argc)
			{
				line.error = "--scene needs a number";
				return line;
			}
			const std::string_view number = argv[++i];
			int scene = -1;
			const auto [end, problem] = std::from_chars(number.data(), number.data() + number.size(), scene);
			if(problem != std::errc() || end != number.data() + number.size() || scene < 0)
			{
				line.error = "--scene needs a number from 0 on, not '" + std::string(number) + "'";
				return line;
			}
			line.scene = scene;
		}
		else
		{
			line.error = "unknown argument '" + std::string(arg) + "'";
			return line;
		}
	}
	return line;
}

#endif // COMMANDLINE_H
