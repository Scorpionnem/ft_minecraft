#include "mbl.hpp"

#include "app/Client.hpp"
#include "app/Server.hpp"


#include "game/world/generation/noise/Noise.hpp" // TODO : remove
#include "platform/Spline.hpp" // TODO : remove
#include <random> // TODO : remove


int	main(int ac, char **av)
{
	try
	{
		(void)ac, (void)av;

		/*===================== SLPINE PRINT =====================*/
		// std::default_random_engine rng(time(NULL));
		// std::uniform_real_distribution<float> uniform_dist(0, 200);
		//
		// Spline spline(Spline::BEZIER, std::vector<vec3f>{
		// 				vec3f(0.f, 50.f, 0.f),
		// 				vec3f(0.f, 0.f, 0.f),
		// 				vec3f(50.f, 0.f, 0.f),
		// 				vec3f(50.f, 50.f, 0.f),
		// 				vec3f(50.f, 100.f, 0.f),
		// 				vec3f(0.f, 100.f, 0.f),
		// 				vec3f(0.f, 50.f, 0.f),
		// 	});
		// // spline.setMinMax({-10, -10, 0}, {60, 110, 0});
		// double u = -.04f;
		// while (true) {
		// 	u += .01f;
		// 	// PRINT "u: " << u ENDL;
		// 	if (u > spline.getNbCurves() + .04f) {
		// 		// break;
		// 		u = -.03f;
		// 		spline.randomiseVertices(rng, spline.getMin(), spline.getMax());
		// 	}
		// 	if (u < 0.f || u > spline.getNbCurves())
		// 		spline.printTerm(u , true, "UPCF");
		// 	else
		// 		spline.printTerm(u , true, "UPILVNAJ");
		// }


		Noise::Worley2D noise;

		// for (double offset = 0.; offset < 100; offset += 0.8) {
		// 	noise.printTerm({4.75, 3.3}, {offset});
		// 	// sleep(1);
		// }

		// noise.printTerm({19.35, 12.15});
		noise.printTerm({8.35, 5.15}, {5});
		// noise.printTerm({9.35, 5.15}, "temperature");
		// noise.printTerm({9.35, 5.15}, "humidity");
		// noise.printTerm({7.35, 4.3});


		// if (ac == 1 || (ac >= 2 && std::string(av[1]) == "client"))
		// {
		// 	Client	client;
		//
		// 	client.run();
		// }
		// else if ((ac >= 2 && std::string(av[1]) == "server"))
		// {
		// 	Server	server;
		//
		// 	int	port = ac == 3 ? std::atoi(av[2]) : 6767;
		//
		// 	server.run(port);
		// }
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		return (1);
	}
	return (0);
}
