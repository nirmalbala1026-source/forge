import type { ApiError } from './types';

// Base API URL from env variable
// In dev with proxy, this should be '' so paths resolve through Vite proxy
export const BASE_URL = import.meta.env.VITE_API_URL ?? 'http://localhost:8080';

// API Key from env
const API_KEY = import.meta.env.VITE_API_KEY ?? '';

export class ApiFetchError extends Error implements ApiError {
  status: number;
  message: string;

  constructor(status: number, message: string) {
    super(message);
    this.status = status;
    this.message = message;
    this.name = 'ApiFetchError';
  }
}

export interface FetchOptions extends RequestInit {
  headers?: Record<string, string>;
}

export async function apiFetch<T>(
  path: string,
  options: FetchOptions = {}
): Promise<T> {
  const url = `${BASE_URL}${path}`;

  const headers: Record<string, string> = {
    'Content-Type': 'application/json',
    'X-API-Key': API_KEY,
    ...options.headers,
  };

  try {
    const response = await fetch(url, {
      ...options,
      headers,
    });

    if (!response.ok) {
      const errorText = await response.text().catch(() => 'Unknown error');
      throw new ApiFetchError(
        response.status,
        errorText || `HTTP ${response.status}: ${response.statusText}`
      );
    }

    // Handle empty responses (e.g., 204)
    if (response.status === 204) {
      return undefined as T;
    }

    return await response.json() as T;
  } catch (error) {
    // Re-throw ApiFetchError as-is
    if (error instanceof ApiFetchError) {
      throw error;
    }

    // Network errors or other fetch failures
    if (error instanceof Error) {
      throw new ApiFetchError(0, `Network error: ${error.message}`);
    }

    throw new ApiFetchError(0, 'Unknown fetch error');
  }
}

// Helper for checking if backend is reachable
export async function checkBackendHealth(): Promise<boolean> {
  try {
    const response = await fetch(`${BASE_URL}/api/v1/health`, {
      method: 'GET',
      headers: {
        'X-API-Key': API_KEY,
      },
    });
    return response.ok;
  } catch {
    return false;
  }
}
