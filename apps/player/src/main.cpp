/*
 *    business grade graphic engine (bg2 engine)
 *    Copyright (C) 2026  Fernando Serrano Carpena
 *
 *    This program is free software: you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation, either version 3 of the License, or
 *    (at your option) any later version.
 *
 *    This program is distributed in the hope that it will be useful,
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *    GNU General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "Application.hpp"
#include "AppDelegate.hpp"

#include <bg2e/app/MainLoop.hpp>
#include <bg2e/app/MessageBox.hpp>
#include <bg2e/draw/EngineConfig.hpp>

#include <exception>
#ifdef BG2E_PACKAGE_PLAYER
#include <PackageCheck.hpp>
#endif
#include <iostream>

int main(int argc, char** argv)
{
#ifdef BG2E_PACKAGE_PLAYER
    if (argc == 2 && std::string_view(argv[1]) == "--bg2e-verify-package")
    {
        return application::verifyPackage();
    }
#endif
    try
    {
        bg2e::app::MainLoop loop(APPLICATION_ID);
        bg2e_player::Application application;
        application.init(argc, argv);
        loop.initWindowConfig(bg2e::app::WindowConfig::maximized(APPLICATION_TITLE));
        return loop.run(&application, bg2e::draw::EngineConfig{});
    }
    catch (const bg2e_player::SceneSelectionCancelled&)
    {
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << APPLICATION_TITLE ": " << error.what() << '\n';
        bg2e::app::MessageBox::showError(APPLICATION_TITLE, error.what());
        return 1;
    }
}
