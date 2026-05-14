import { useBackendStatus } from '../context/BackendStatusContext';

export function HealthIndicator() {
  const { isConnected, isChecking } = useBackendStatus();

  const dotColor = isChecking ? '#F59E0B' : isConnected ? '#10B981' : '#EF4444';
  const text = isChecking
    ? 'Checking...'
    : isConnected
    ? 'Backend connected'
    : 'Backend offline — demo mode';

  return (
    <div
      style={{
        display: 'flex',
        alignItems: 'center',
        gap: '8px',
        padding: '8px 12px',
        fontSize: '12px',
        color: '#6B7280',
      }}
    >
      <div
        style={{
          width: '8px',
          height: '8px',
          borderRadius: '50%',
          backgroundColor: dotColor,
          animation: isChecking ? 'pulse 1.5s infinite' : undefined,
        }}
      />
      <span>{text}</span>

      <style>{`
        @keyframes pulse {
          0%, 100% { opacity: 1; }
          50% { opacity: 0.5; }
        }
      `}</style>
    </div>
  );
}
