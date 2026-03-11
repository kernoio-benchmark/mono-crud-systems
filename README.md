        # mono-crud-systems

        Polyglot CRUD monorepo — 3 services sharing a single Postgres instance.

        ## Services

        | Service           | Port | Health endpoint |
|-------------------|------|-----------------|
| go-gin             | 9170 | `http://localhost:9170/health` |
| rust-axum          | 9171 | `http://localhost:9171/health` |
| cpp-crow           | 9172 | `http://localhost:9172/health` |

        ## Run

        ```bash
        docker compose up --build
        ```

        ## Verify

        ```bash
        curl http://localhost:9170/health &&   curl http://localhost:9171/health &&   curl http://localhost:9172/health
        ```
