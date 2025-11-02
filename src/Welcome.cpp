/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Welcome.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/04 18:32:01 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/31 20:07:33 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../include/Server.hpp"

void    Hello_IRC(t_serv *server)
{
	std::string welcome = welcome_msg();
	send(server->new_fd, welcome.c_str(), welcome.size(), 0);
}

std::string  welcome_msg()
{
	std::string welcome = BOLDGREEN;
	welcome.append(" .----------------.  .----------------.  .----------------. \r\n");
	welcome.append("| .--------------. || .--------------. || .--------------. |\r\n");
	welcome.append("| |     _____    | || |  _______     | || |     ______   | |\r\n");
	welcome.append("| |    |_   _|   | || | |_   __ \\    | || |   .' ___  |  | |\r\n");
	welcome.append("| |      | |     | || |   | |__) |   | || |  / .'   \\_|  | |\r\n");
	welcome.append("| |      | |     | || |   |  __ /    | || |  | |         | |\r\n");
	welcome.append("| |     _| |_    | || |  _| |  \\ \\_  | || |  \\ `.___.'\\  | |\r\n");
	welcome.append("| |    |_____|   | || | |____| |___| | || |   `._____.'  | |\r\n");
	welcome.append("| |              | || |              | || |              | |\r\n");
	welcome.append("| '--------------' || '--------------' || '--------------' |\r\n");
	welcome.append("|     Internet 	   ||      Relay       ||	Chat	   |\r\n");
	welcome.append(" '----------------'  '----------------'  '----------------' \r\n");
	welcome.append("\r\n");
	welcome.append(BOLDBLUE);
	welcome.append("You need to login so you can start chatting, type HELP for more info\r\n");
	welcome.append(RESET);
	return (welcome);
}
