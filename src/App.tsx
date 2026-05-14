import { BackendStatusProvider } from './context/BackendStatusContext';
import { DemoModeBanner } from './components/DemoModeBanner';
import { HealthIndicator } from './components/HealthIndicator';

function App() {
  return (
    <BackendStatusProvider>
      <div style={{ display: 'flex', flexDirection: 'column', height: '100vh' }}>
        <DemoModeBanner />

        <div style={{ display: 'flex', flex: 1 }}>
          {/* Sidebar */}
          <aside
            style={{
              width: '250px',
              backgroundColor: '#F9FAFB',
              borderRight: '1px solid #E5E7EB',
              padding: '20px',
              display: 'flex',
              flexDirection: 'column',
              justifyContent: 'space-between',
            }}
          >
            <div>
              <h1 style={{ fontSize: '20px', fontWeight: 600, marginBottom: '24px' }}>
                Forge
              </h1>
              <nav>
                <ul style={{ listStyle: 'none', padding: 0 }}>
                  {['Dashboard', 'Trends', 'Segments', 'Recommendations', 'Ingest Data'].map(
                    (item) => (
                      <li
                        key={item}
                        style={{
                          padding: '12px 16px',
                          marginBottom: '4px',
                          borderRadius: '6px',
                          cursor: 'pointer',
                          color: '#374151',
                          fontSize: '14px',
                        }}
                        onMouseEnter={(e) => {
                          e.currentTarget.style.backgroundColor = '#F3F4F6';
                        }}
                        onMouseLeave={(e) => {
                          e.currentTarget.style.backgroundColor = 'transparent';
                        }}
                      >
                        {item}
                      </li>
                    )
                  )}
                </ul>
              </nav>
            </div>

            {/* Bottom section with health indicator */}
            <div>
              <div
                style={{
                  padding: '12px',
                  borderTop: '1px solid #E5E7EB',
                  marginBottom: '8px',
                }}
              >
                <HealthIndicator />
              </div>
              <div
                style={{
                  display: 'flex',
                  alignItems: 'center',
                  gap: '12px',
                  padding: '12px',
                }}
              >
                <div
                  style={{
                    width: '32px',
                    height: '32px',
                    borderRadius: '50%',
                    backgroundColor: '#E5E7EB',
                    display: 'flex',
                    alignItems: 'center',
                    justifyContent: 'center',
                    fontSize: '14px',
                    fontWeight: 500,
                    color: '#6B7280',
                  }}
                >
                  U
                </div>
                <div>
                  <div style={{ fontSize: '14px', fontWeight: 500, color: '#374151' }}>
                    User
                  </div>
                  <div style={{ fontSize: '12px', color: '#6B7280' }}>
                    All systems operational
                  </div>
                </div>
              </div>
            </div>
          </aside>

          {/* Main content */}
          <main style={{ flex: 1, padding: '24px', backgroundColor: '#FFFFFF' }}>
            <h2 style={{ fontSize: '24px', fontWeight: 600, marginBottom: '16px' }}>
              Welcome to Forge
            </h2>
            <p style={{ color: '#6B7280', lineHeight: '1.6' }}>
              Forge is an AI-powered FMCG intelligence platform for the Indian market.
              Connect to the C++ backend to analyze trends, segment consumers, and
              generate product recommendations.
            </p>

            <div
              style={{
                marginTop: '32px',
                padding: '24px',
                backgroundColor: '#F9FAFB',
                borderRadius: '8px',
              }}
            >
              <h3 style={{ fontSize: '18px', fontWeight: 600, marginBottom: '12px' }}>
                Quick Start
              </h3>
              <ol style={{ paddingLeft: '20px', color: '#374151', lineHeight: '1.8' }}>
                <li>
                  <strong>Backend + Frontend:</strong> Run{' '}
                  <code style={{ backgroundColor: '#E5E7EB', padding: '2px 6px', borderRadius: '4px' }}>
                    npm run start
                  </code>
                </li>
                <li>
                  <strong>Frontend only (demo):</strong> Run{' '}
                  <code style={{ backgroundColor: '#E5E7EB', padding: '2px 6px', borderRadius: '4px' }}>
                    npm run frontend:only
                  </code>
                </li>
                <li>
                  <strong>API Base URL:</strong> {import.meta.env.VITE_API_URL || '(using proxy)'}
                </li>
                <li>
                  <strong>Backend Port:</strong> 8080 (configured in config.json)
                </li>
              </ol>
            </div>
          </main>
        </div>
      </div>
    </BackendStatusProvider>
  );
}

export default App;
