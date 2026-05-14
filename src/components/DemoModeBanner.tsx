import { AlertTriangle } from 'lucide-react';
import { useBackendStatus } from '../context/BackendStatusContext';

export function DemoModeBanner() {
  const { isDemoMode } = useBackendStatus();

  if (!isDemoMode) return null;

  return (
    <div
      style={{
        backgroundColor: '#FEF3C7',
        borderBottom: '1px solid #F59E0B',
        padding: '12px 16px',
        display: 'flex',
        alignItems: 'center',
        justifyContent: 'center',
        gap: '8px',
        color: '#92400E',
        fontSize: '14px',
        fontWeight: 500,
      }}
    >
      <AlertTriangle size={16} />
      <span>Using demo data — backend offline</span>
    </div>
  );
}
