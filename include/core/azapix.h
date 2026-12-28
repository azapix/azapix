/* Global azapix engine instance exported. */

CoreExport extern azapix *Instance;

/*
 * Main azapix class.
 * Coordinates daemon startup, configuration, logging and model servin
 */

class CoreExport azapix
{
   private:

     /* Open the configured logs and start the daemon */

     bool StartServer();

     /* Prepare the model directory and cache */

     void InitializeCore();

     /* Log the listener address and active log streams */

     void StartupBanner() const;

     /* Run the inference HTTP event loop */

     int RunServer();

   public:

     std::unique_ptr<ServerConfig> Config;
     std::unique_ptr<LogManager> Logs;

};

int main(int argc, char **argv);

