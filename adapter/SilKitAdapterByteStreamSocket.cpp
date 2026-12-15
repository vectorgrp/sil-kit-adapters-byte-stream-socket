// SPDX-FileCopyrightText: Copyright 2025 Vector Informatik GmbH
// SPDX-License-Identifier: MIT

#include "SilKitAdapterByteStreamSocket.hpp"

#include <chrono>
#include <iostream>
#include <thread>

#include "common/Cli.hpp"
#include "common/Parsing.hpp"
#include "common/ParticipantCreation.hpp"
#include "common/SocketToBytesPubSubAdapter.hpp"

using namespace adapters;
using namespace bytes_socket;
using namespace util;

const std::string adapters::bytestreamArg = "--socket-to-byte-stream";
const std::string adapters::unixBytestreamArg = "--unix-socket-to-byte-stream";
const std::string adapters::defaultParticipantName = "SilKitAdapterByteStreamSocket";

void PrintVersion()
{
    std::cout << "SIL Kit Adapter Byte Stream Socket - version: " << SILKIT_ADAPTER_VERSION << std::endl;
}

void print_help(bool userRequested = false)
{
    // clang-format off
    std::cout << "Usage (defaults in curly braces if you omit the switch):" << std::endl
        << "sil-kit-adapter-byte-stream-socket [" << participantNameArg
        << " <participant's name{"<< defaultParticipantName <<"}>]\n"
        "  ["
        << configurationArg
        << " <path to .silkit.yaml or .json configuration file>]\n"
        "  ["
        << regUriArg
        << " silkit://<host{localhost}>:<port{8501}>]\n"
        "  ["
        << logLevelArg
        << " <Trace|Debug|Warn|{Info}|Error|Critical|Off>]\n"
        " [["
        << bytestreamArg << "\n"
        << help::SocketAdapterArgumentHelp("<host>:<port>[@<local port>]", "    ")
        << "\n ]]\n"
        << " [["
        << unixBytestreamArg << "\n"
        << help::SocketAdapterArgumentHelp("<path to socket identifier>", "    ")
        << "\n ]]\n"
        "\n"
        "There needs to be at least one "
        << bytestreamArg << " argument. Each socket must be unique.\n"
        "Optionally, @<local port> binds a " << bytestreamArg
        << " socket to that source port before connecting.\n"
        "SIL Kit-specific CLI arguments will be overwritten by the config file passed by "
        << configurationArg << ".\n";

    std::cout << "\n"
        "Example:\n"
        "sil-kit-adapter-byte-stream-socket "
        << participantNameArg << " BytestreamAdapter " << bytestreamArg
        << " localhost:12345,toSocket,fromSocket\n";

    std::cout << "\nExample with two sockets to one server, told apart by their local port:\n"
        "sil-kit-adapter-byte-stream-socket "
        << bytestreamArg << " 127.0.0.1:6789@19000,toSocket,fromSocket "
        << bytestreamArg << " 127.0.0.1:6789@19001,diagToSocket,diagFromSocket\n";

    std::cout << "\nPass "<< versionArg <<" to get the version of the Adapter.\n";

    if (!userRequested)
        std::cout << "\n"
        "Pass "
        << helpArg << " to get this message.\n";
    // clang-format on
}

int main(int argc, char **argv)
{
    if (findArg(argc, argv, versionArg, argv) != NULL)
    {
        PrintVersion();
        return CodeSuccess;
    }

    PrintVersion();

    if (findArg(argc, argv, helpArg, argv) != NULL)
    {
        print_help(true);
        return CodeSuccess;
    }

    asio::io_context ioContext;
    try
    {
        throwInvalidCliIf(thereAreUnknownArguments(
            argc, argv,
            {&bytestreamArg, &regUriArg, &logLevelArg, &participantNameArg, &configurationArg, &unixBytestreamArg},
            {&helpArg}));

        SilKit::Services::Logging::ILogger *logger;
        SilKit::Services::Orchestration::ILifecycleService *lifecycleService;
        std::promise<void> runningStatePromise;

        std::string participantName = defaultParticipantName;
        const auto participant =
            CreateParticipant(argc, argv, logger, &participantName, &lifecycleService, &runningStatePromise);

        std::vector<std::unique_ptr<SocketToBytesPubSubAdapter>> transmitters;

        // set to ensure the provided sockets are unique (text-based)
        std::set<std::string> alreadyProvidedSockets;

        unsigned numberOfRequestedAdaptations = 0;

        foreachArgDo(argc, argv, bytestreamArg, [&](char *arg) -> void {
            ++numberOfRequestedAdaptations;
            transmitters.emplace_back(SocketToBytesPubSubAdapter::parseArgument(
                arg, alreadyProvidedSockets, participantName, ioContext, participant.get(), logger, false));
        });

        foreachArgDo(argc, argv, unixBytestreamArg, [&](char *arg) -> void {
            ++numberOfRequestedAdaptations;
            transmitters.emplace_back(SocketToBytesPubSubAdapter::parseArgument(
                arg, alreadyProvidedSockets, participantName, ioContext, participant.get(), logger, true));
        });

        if (numberOfRequestedAdaptations == 0)
        {
            logger->Error("No " + bytestreamArg + " argument, exiting.");
            throw InvalidCli();
        }
        auto finalStateFuture = lifecycleService->StartLifecycle();

        std::thread ioContextThread([&]() -> void { ioContext.run(); });

        promptForExit();

        Stop(ioContext, ioContextThread, *logger, &runningStatePromise, lifecycleService, &finalStateFuture);
    }
    catch (const SilKit::ConfigurationError &error)
    {
        std::cerr << "Invalid configuration: " << error.what() << std::endl;
        return CodeErrorConfiguration;
    }
    catch (const InvalidCli &)
    {
        print_help();
        std::cerr << std::endl << "Invalid command line arguments." << std::endl;
        return CodeErrorCli;
    }
    catch (const SilKit::SilKitError &error)
    {
        std::cerr << "SIL Kit runtime error: " << error.what() << std::endl;
        return CodeErrorOther;
    }
    catch (const std::exception &error)
    {
        std::cerr << "Something went wrong: " << error.what() << std::endl;
        return CodeErrorOther;
    }

    return CodeSuccess;
}
