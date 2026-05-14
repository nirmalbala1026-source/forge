import React, { createContext, useContext, useState, useEffect, useCallback } from 'react';
import { checkBackendHealth } from '../api/client';

interface BackendStatus {
  isConnected: boolean;
  isDemoMode: boolean;
  lastChecked: Date | null;
  isChecking: boolean;
}

interface BackendStatusContextType extends BackendStatus {
  checkNow: () => Promise<void>;
}

const BackendStatusContext = createContext<BackendStatusContextType | undefined>(undefined);

const CHECK_INTERVAL = 30000; // 30 seconds

export function BackendStatusProvider({ children }: { children: React.ReactNode }) {
  const [status, setStatus] = useState<BackendStatus>({
    isConnected: false,
    isDemoMode: true,
    lastChecked: null,
    isChecking: false,
  });

  const checkNow = useCallback(async () => {
    setStatus(prev => ({ ...prev, isChecking: true }));

    try {
      const isHealthy = await checkBackendHealth();
      setStatus({
        isConnected: isHealthy,
        isDemoMode: !isHealthy,
        lastChecked: new Date(),
        isChecking: false,
      });
    } catch {
      setStatus({
        isConnected: false,
        isDemoMode: true,
        lastChecked: new Date(),
        isChecking: false,
      });
    }
  }, []);

  useEffect(() => {
    // Initial check
    checkNow();

    // Set up interval
    const interval = setInterval(checkNow, CHECK_INTERVAL);

    return () => clearInterval(interval);
  }, [checkNow]);

  return (
    <BackendStatusContext.Provider value={{ ...status, checkNow }}>
      {children}
    </BackendStatusContext.Provider>
  );
}

export function useBackendStatus() {
  const context = useContext(BackendStatusContext);
  if (context === undefined) {
    throw new Error('useBackendStatus must be used within a BackendStatusProvider');
  }
  return context;
}
