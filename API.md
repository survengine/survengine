# Surv Engine API

## Life cycle

Game engine works in several states:

1. Window System initialization.

   Starts before `preinit`. Without it there are no reason to start.
   
2. `preinit` itself
   
   Here you can setup your engine, and your own external dependencies, like `ECS` system, or preload resources. Window not spawned yet.

3. Window spawn.

   It spawns right after preinit. If it fails - game not starts.
   Render system attaches here to it.
  
6. Game loop

  1. Load scene if it loaded
  2. Process input
  3. Update physics
  4. Render step

7. `postterminate`
8. Window destruction
9. Render termination
10. Window system termination
11. Exit with status

## Render

### Shaders

### 

## Credits
