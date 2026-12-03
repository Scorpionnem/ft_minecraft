#include "mbl.hpp"

#include "app/Client.hpp"
#include "app/Server.hpp"


#include "game/world/generation/noise/Noise.hpp" // TODO : remove
int	main(int ac, char **av)
{
	try
	{
		(void)ac, (void)av;
		Noise::Worley2D noise;

		// noise.printTerm({19.35, 12.15});
		noise.printTerm({8.35, 5.15});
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
